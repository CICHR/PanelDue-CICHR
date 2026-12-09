#!/usr/bin/env python3
"""Make RepRapFirmware filament folders from OrcaSlicer filament profiles.

Pick a printer profile from OrcaSlicer, tick the filaments made for it, and the
tool writes /filaments/<name>/load.g, unload.g and config.g for each one. Copy
the folders to the printer's SD card, or upload them over the network. The
PanelDue CICHR Filaments page lists these folders and runs them with M701/M702/M703.

GUI:  python orca_filaments.py
CLI:  python orca_filaments.py --list-printers
      python orca_filaments.py --printer "CC_FFFT02 0.4 nozzle" --out D:/
"""

from __future__ import annotations

import argparse
import json
import math
import os
import re
import sys
import urllib.parse
import urllib.request
from dataclasses import dataclass, field
from datetime import datetime
from pathlib import Path

PANEL_NAME_LIMIT = 20                     # PanelDue CICHR skips longer folder names
BAD_NAME_CHARS = re.compile(r'[\\/:*?"<>|\'{};]')


# ---------------------------------------------------------------- profiles

def default_orca_dir() -> Path:
    if sys.platform == "win32":
        return Path(os.environ.get("APPDATA", Path.home() / "AppData/Roaming")) / "OrcaSlicer"
    if sys.platform == "darwin":
        return Path.home() / "Library/Application Support/OrcaSlicer"
    return Path.home() / ".config/OrcaSlicer"


def first(value, default=None):
    """OrcaSlicer stores most filament values as one-element lists; 'nil' means not set."""
    if isinstance(value, list):
        value = value[0] if value else None
    if value is None or value == "nil" or value == "":
        return default
    return value


def num(value, default: float = 0.0) -> float:
    value = first(value)
    if value is None:
        return default
    try:
        return float(str(value).rstrip("%"))
    except ValueError:
        return default


def fmt(x: float) -> str:
    """Short number for G-code: 240.0 -> 240, 0.160 -> 0.16."""
    text = f"{x:.3f}".rstrip("0").rstrip(".")
    return text if text not in ("", "-0") else "0"


@dataclass
class Profile:
    name: str
    path: Path
    data: dict
    user: bool


class ProfileStore:
    """All OrcaSlicer machine and filament profiles stored as JSON, with inheritance resolved."""

    def __init__(self, orca_dir: Path):
        self.orca_dir = orca_dir
        self.by_name: dict[str, Profile] = {}
        self.printers: list[Profile] = []
        self.filaments: list[Profile] = []
        self.warnings: list[str] = []
        self._load()

    def _read(self, path: Path) -> dict | None:
        try:
            data = json.loads(path.read_text(encoding="utf-8"))
        except (OSError, ValueError):
            return None
        return data if isinstance(data, dict) and isinstance(data.get("name"), str) else None

    def _load(self):
        user_root = self.orca_dir / "user"
        if not user_root.is_dir():
            raise FileNotFoundError(f"No OrcaSlicer user folder at {user_root}")

        # System profiles first so user profiles with the same name win.
        # Recent OrcaSlicer versions pack system profiles into .opc files; only loose JSON is readable.
        for root in (self.orca_dir / "system",):
            for path in root.rglob("*.json") if root.is_dir() else ():
                data = self._read(path)
                if data:
                    self.by_name[data["name"]] = Profile(data["name"], path, data, False)

        for kind, target in (("machine", self.printers), ("filament", self.filaments)):
            for path in sorted(user_root.glob(f"*/{kind}/**/*.json")):
                data = self._read(path)
                if not data:
                    continue                      # e.g. laser module files kept next to the profiles
                profile = Profile(data["name"], path, data, True)
                self.by_name[profile.name] = profile
                target.append(profile)

        self.printers = [p for p in self.printers
                         if self.resolve(p).get("printer_technology", "FFF") == "FFF"]
        self.printers.sort(key=lambda p: p.name.lower())

    def resolve(self, profile: Profile) -> dict:
        """Profile values merged over its 'inherits' chain."""
        chain = [profile.data]
        parent = profile.data.get("inherits", "")
        seen = {profile.name}
        while parent and parent not in seen:
            seen.add(parent)
            found = self.by_name.get(parent)
            if not found:
                note = f'"{profile.name}" inherits "{parent}", which is not readable; its own values are used'
                if note not in self.warnings:
                    self.warnings.append(note)
                break
            chain.append(found.data)
            parent = found.data.get("inherits", "")
        merged: dict = {}
        for data in reversed(chain):
            merged.update(data)
        return merged

    def filaments_for(self, printer: Profile, include_generic: bool) -> list[tuple[Profile, dict, bool]]:
        """(profile, resolved values, made for this printer) for every usable filament."""
        result = []
        for fil in self.filaments:
            values = self.resolve(fil)
            listed = values.get("compatible_printers") or []
            if printer.name in listed:
                result.append((fil, values, True))
            elif not listed and include_generic:
                result.append((fil, values, False))
        result.sort(key=lambda item: (not item[2], item[0].name.lower()))
        return result


# ---------------------------------------------------------------- names

def default_rrf_name(profile_name: str, vendor: str | None) -> str:
    """'DevilDesign PETG CERNA @CC_FFFT02 0.4 nozzle' -> 'DevilDesign PETG CERNA', shortened to fit the panel."""
    name = profile_name.split(" @", 1)[0].strip()
    name = BAD_NAME_CHARS.sub("-", name)
    name = re.sub(r"\s+", " ", name).strip(" .")
    if len(name) > PANEL_NAME_LIMIT and vendor and name.lower().startswith(vendor.lower() + " "):
        name = name[len(vendor) + 1:]
    if len(name) > PANEL_NAME_LIMIT:
        name = name[:PANEL_NAME_LIMIT].rstrip(" .-")
    return name or "Filament"


def check_rrf_name(name: str) -> str | None:
    """Problem with a folder name, or None when it is fine."""
    if not name.strip():
        return "name is empty"
    if BAD_NAME_CHARS.search(name):
        return 'name contains one of \\ / : * ? " < > | \' { } ;'
    if name != name.strip() or name.endswith("."):
        return "name starts or ends with a space or ends with a dot"
    if len(name) > PANEL_NAME_LIMIT:
        return f"name is longer than {PANEL_NAME_LIMIT} characters, PanelDue CICHR would not list it"
    return None


# ---------------------------------------------------------------- G-code

@dataclass
class Options:
    feed_length: float = 0.0          # mm moved fast before purging (bowden tube or a parked MMU filament)
    purge_length: float = 30.0        # mm pushed through the nozzle at purge speed
    unload_length: float = 80.0       # mm pulled back after the tip is formed
    always_write_pa: bool = False     # write M572 even when pressure advance is off in OrcaSlicer


@dataclass
class FilamentJob:
    profile: Profile
    values: dict
    rrf_name: str
    use: bool = True
    exact: bool = True
    files: dict[str, str] = field(default_factory=dict)


def describe(values: dict) -> dict:
    nozzle = num(values.get("nozzle_temperature"), 0)
    diameter = num(values.get("filament_diameter"), 1.75)
    area = math.pi * diameter * diameter / 4
    mvs = num(values.get("filament_max_volumetric_speed"), 10)
    return {
        "type": first(values.get("filament_type"), "?"),
        "vendor": first(values.get("filament_vendor"), ""),
        "nozzle": nozzle,
        "low": num(values.get("nozzle_temperature_range_low"), nozzle),
        "high": num(values.get("nozzle_temperature_range_high"), nozzle),
        "idle": num(values.get("idle_temperature"), 0),
        "hot_plate": num(values.get("hot_plate_temp"), 0),
        "textured_plate": num(values.get("textured_plate_temp"), 0),
        "cool_plate": num(values.get("cool_plate_temp"), 0),
        "eng_plate": num(values.get("eng_plate_temp"), 0),
        "pa": num(values.get("pressure_advance"), 0),
        "pa_on": first(values.get("enable_pressure_advance"), "0") == "1",
        "mvs": mvs,
        # purge at half the maximum volumetric speed, never faster than the loading speed
        "purge_speed": min(0.5 * mvs / area, num(values.get("filament_loading_speed"), 15) or 15),
        "load_speed": num(values.get("filament_loading_speed"), 15) or 15,
        "unload_start": num(values.get("filament_unloading_speed_start"), 50) or 50,
        "unload_speed": num(values.get("filament_unloading_speed"), 50) or 50,
        "retract": num(values.get("filament_retraction_length"), -1),
        "retract_speed": num(values.get("filament_retraction_speed"), -1),
        "z_hop": num(values.get("filament_z_hop"), -1),
    }


def cmd(code: str, comment: str = "") -> str:
    """G-code line with its comment lined up."""
    return f"{code:<25} ; {comment}" if comment else code


def feed(mm_per_s: float) -> str:
    return str(max(1, round(mm_per_s * 60)))


def header(job: FilamentJob, d: dict, what: str) -> list[str]:
    plates = ", ".join(f"{label} {fmt(d[key])} C" for key, label in
                       (("hot_plate", "smooth PEI"), ("textured_plate", "textured PEI"),
                        ("cool_plate", "cool plate"), ("eng_plate", "engineering plate")) if d[key] > 0)
    lines = [
        f'; {what} for filament "{job.rrf_name}"',
        f'; Made from OrcaSlicer profile "{job.profile.name}" on {datetime.now():%Y-%m-%d}',
        f'; {" ".join(x for x in (d["vendor"], d["type"]) if x)}: nozzle {fmt(d["nozzle"])} C ({fmt(d["low"])}-{fmt(d["high"])} C)',
    ]
    if plates:
        lines.append(f"; Bed: {plates}")
    lines.append("")
    return lines


def make_load(job: FilamentJob, d: dict, opt: Options) -> str:
    g = header(job, d, "load.g")
    g += [
        "; M701 runs this file. PanelDue CICHR selects the tool (T<n>) first.",
        "if state.currentTool < 0",
        '  abort "Select a tool before loading filament"',
        f'M291 P{{"Heating T" ^ state.currentTool ^ " to {fmt(d["nozzle"])} C for {job.rrf_name}"}} R"Load filament" S1 T10',
        cmd(f"M109 S{fmt(d['nozzle'])}", "set the tool temperature and wait"),
        cmd("M83", "relative extrusion"),
    ]
    if opt.feed_length > 0:
        g.append(cmd(f"G1 E{fmt(opt.feed_length)} F{feed(d['load_speed'])}", "feed the filament to the nozzle"))
    if opt.purge_length > 0:
        g.append(cmd(f"G1 E{fmt(opt.purge_length)} F{feed(d['purge_speed'])}", "purge the old material"))
    g += ["M400", 'M291 P"Filament loaded" R"Load filament" S1 T3', ""]
    return "\n".join(g)


def make_unload(job: FilamentJob, d: dict, opt: Options) -> str:
    g = header(job, d, "unload.g")
    g += [
        "; M702 runs this file for the filament loaded in the current tool.",
        "if state.currentTool < 0",
        '  abort "Select a tool before unloading filament"',
        f'M291 P{{"Heating T" ^ state.currentTool ^ " to {fmt(d["nozzle"])} C to unload {job.rrf_name}"}} R"Unload filament" S1 T10',
        cmd(f"M109 S{fmt(d['nozzle'])}", "heat so the tip comes out soft"),
        cmd("M83", "relative extrusion"),
        cmd("G1 E5 F300", "push a little so the tip is molten"),
        cmd(f"G1 E-15 F{feed(d['unload_start'])}", "pull the tip out of the melt zone"),
    ]
    if opt.unload_length > 15:
        g.append(cmd(f"G1 E-{fmt(opt.unload_length - 15)} F{feed(d['unload_speed'])}", "pull the filament out"))
    g += ["M400", 'M291 P"Filament unloaded" R"Unload filament" S1 T3', ""]
    return "\n".join(g)


def make_config(job: FilamentJob, d: dict, opt: Options, machine: dict) -> str:
    g = header(job, d, "config.g")
    g.append("; M703 runs this file after loading. It sets the values that belong to this filament.")
    body, notes = [], []
    pa_line = cmd(f"M572 D{{tools[state.currentTool].extruders[0]}} S{fmt(d['pa'])}", "pressure advance")
    if d["pa_on"] or opt.always_write_pa:
        body.append(pa_line)
    else:
        notes.append(f"; Pressure advance is off in OrcaSlicer ({fmt(d['pa'])}). To use it here:")
        notes.append(f"; {pa_line}")
    if d["idle"] > 0:
        body.append(cmd(f"M568 P{{state.currentTool}} R{fmt(d['idle'])}", "standby temperature"))
    if first(machine.get("use_firmware_retraction"), "0") == "1":
        length = d["retract"] if d["retract"] >= 0 else num(machine.get("retraction_length"), 0.8)
        speed = d["retract_speed"] if d["retract_speed"] >= 0 else num(machine.get("retraction_speed"), 30)
        hop = d["z_hop"] if d["z_hop"] >= 0 else num(machine.get("z_hop"), 0)
        body.append(cmd(f"M207 S{fmt(length)} F{feed(speed)} Z{fmt(hop)}", "firmware retraction"))
    g += notes
    if body:
        g.append("if state.currentTool >= 0")
        g += ["  " + line for line in body]
    else:
        g.append("; Nothing else to set for this filament.")
    g.append("")
    return "\n".join(g)


def build_files(job: FilamentJob, opt: Options, machine: dict) -> dict[str, str]:
    d = describe(job.values)
    return {
        "load.g": make_load(job, d, opt),
        "unload.g": make_unload(job, d, opt),
        "config.g": make_config(job, d, opt, machine),
    }


def validate(jobs: list[FilamentJob]) -> list[str]:
    problems, seen = [], {}
    for job in jobs:
        issue = check_rrf_name(job.rrf_name)
        if issue:
            problems.append(f'"{job.rrf_name}" ({job.profile.name}): {issue}')
        key = job.rrf_name.lower()
        if key in seen:
            problems.append(f'"{job.rrf_name}" is used for both "{seen[key]}" and "{job.profile.name}"')
        seen[key] = job.profile.name
    return problems


# ---------------------------------------------------------------- output

def filaments_root(out_dir: Path) -> Path:
    """Write into out_dir itself if it is already a 'filaments' folder, else into out_dir/filaments."""
    return out_dir if out_dir.name.lower() == "filaments" else out_dir / "filaments"


def export(jobs: list[FilamentJob], out_dir: Path) -> list[Path]:
    written = []
    root = filaments_root(out_dir)
    for job in jobs:
        folder = root / job.rrf_name
        folder.mkdir(parents=True, exist_ok=True)
        for filename, text in job.files.items():
            path = folder / filename
            path.write_text(text, encoding="utf-8", newline="\n")
            written.append(path)
    return written


class RrfUploader:
    """Uploads over the RepRapFirmware HTTP API (Duet in standalone mode)."""

    def __init__(self, host: str, password: str = "", timeout: float = 10):
        host = host.strip().rstrip("/")
        self.base = host if host.startswith(("http://", "https://")) else "http://" + host
        self.password = password
        self.timeout = timeout
        self.opener = urllib.request.build_opener(urllib.request.HTTPCookieProcessor())

    def _call(self, path: str, query: dict, body: bytes | None = None) -> dict:
        url = f"{self.base}/{path}?{urllib.parse.urlencode(query, quote_via=urllib.parse.quote)}"
        request = urllib.request.Request(url, data=body, method="POST" if body is not None else "GET")
        if body is not None:
            request.add_header("Content-Type", "application/octet-stream")
        with self.opener.open(request, timeout=self.timeout) as response:
            return json.loads(response.read().decode("utf-8") or "{}")

    def connect(self):
        reply = self._call("rr_connect", {"password": self.password,
                                          "time": datetime.now().strftime("%Y-%m-%dT%H:%M:%S")})
        err = reply.get("err", 0)
        if err == 1:
            raise RuntimeError("the printer rejected the password")
        if err:
            raise RuntimeError(f"rr_connect failed (err {err})")

    def upload(self, jobs: list[FilamentJob], progress=None) -> int:
        self.connect()
        count = 0
        try:
            self._call("rr_mkdir", {"dir": "0:/filaments"})
            for job in jobs:
                folder = f"0:/filaments/{job.rrf_name}"
                self._call("rr_mkdir", {"dir": folder})          # err when it exists already: fine
                for filename, text in job.files.items():
                    reply = self._call("rr_upload", {"name": f"{folder}/{filename}",
                                                     "time": datetime.now().strftime("%Y-%m-%dT%H:%M:%S")},
                                       text.encode("utf-8"))
                    if reply.get("err", 0):
                        raise RuntimeError(f"upload of {folder}/{filename} failed")
                    count += 1
                    if progress:
                        progress(f"{folder}/{filename}")
        finally:
            try:
                self._call("rr_disconnect", {})
            except OSError:
                pass
        return count


# ---------------------------------------------------------------- jobs

def make_jobs(store: ProfileStore, printer: Profile, include_generic: bool) -> list[FilamentJob]:
    jobs, used = [], set()
    for profile, values, exact in store.filaments_for(printer, include_generic):
        name = default_rrf_name(profile.name, first(values.get("filament_vendor")))
        base, n = name, 2
        while name.lower() in used:                     # two profiles that shorten to the same name
            suffix = f" {n}"
            name = base[:PANEL_NAME_LIMIT - len(suffix)].rstrip() + suffix
            n += 1
        used.add(name.lower())
        jobs.append(FilamentJob(profile, values, name, use=exact, exact=exact))
    return jobs


# ---------------------------------------------------------------- GUI

def run_gui(store: ProfileStore):
    import tkinter as tk
    from tkinter import filedialog, messagebox, ttk

    root = tk.Tk()
    root.title("OrcaSlicer filaments to RepRapFirmware")
    root.geometry("980x620")
    root.minsize(760, 460)

    printer_names = [p.name for p in store.printers]
    state = {"jobs": []}

    top = ttk.Frame(root, padding=8)
    top.pack(fill="x")
    ttk.Label(top, text="Printer:").pack(side="left")
    printer_var = tk.StringVar(value=printer_names[0] if printer_names else "")
    printer_box = ttk.Combobox(top, textvariable=printer_var, values=printer_names, state="readonly", width=42)
    printer_box.pack(side="left", padx=6)
    generic_var = tk.BooleanVar(value=False)
    ttk.Checkbutton(top, text="Also list filaments not tied to a printer", variable=generic_var,
                    command=lambda: reload_jobs()).pack(side="left", padx=10)

    columns = ("use", "rrf", "profile", "type", "nozzle", "bed", "pa")
    headings = {"use": "Use", "rrf": f"Folder name (max {PANEL_NAME_LIMIT})", "profile": "OrcaSlicer profile",
                "type": "Type", "nozzle": "Nozzle °C", "bed": "Bed °C", "pa": "PA"}
    widths = {"use": 44, "rrf": 200, "profile": 330, "type": 70, "nozzle": 80, "bed": 110, "pa": 60}
    mid = ttk.Frame(root, padding=(8, 0))
    mid.pack(fill="both", expand=True)
    tree = ttk.Treeview(mid, columns=columns, show="headings", selectmode="browse")
    for col in columns:
        tree.heading(col, text=headings[col])
        tree.column(col, width=widths[col], anchor="w" if col in ("rrf", "profile") else "center",
                    stretch=col == "profile")
    scroll = ttk.Scrollbar(mid, orient="vertical", command=tree.yview)
    tree.configure(yscrollcommand=scroll.set)
    tree.pack(side="left", fill="both", expand=True)
    scroll.pack(side="right", fill="y")
    tree.tag_configure("bad", foreground="#c0392b")
    tree.tag_configure("generic", foreground="#777777")

    opts = ttk.LabelFrame(root, text="Load and unload", padding=8)
    opts.pack(fill="x", padx=8, pady=6)
    feed_var = tk.StringVar(value="0")
    purge_var = tk.StringVar(value="30")
    unload_var = tk.StringVar(value="80")
    pa_var = tk.BooleanVar(value=False)
    for label, var, hint in (("Feed length", feed_var, "mm (0 for direct drive)"),
                             ("Purge length", purge_var, "mm"),
                             ("Unload length", unload_var, "mm")):
        cell = ttk.Frame(opts)
        cell.pack(side="left", padx=(0, 16))
        ttk.Label(cell, text=label).pack(side="left")
        ttk.Entry(cell, textvariable=var, width=6).pack(side="left", padx=4)
        ttk.Label(cell, text=hint, foreground="#666666").pack(side="left")
    ttk.Checkbutton(opts, text="Always write pressure advance",
                    variable=pa_var).pack(side="left")

    bottom = ttk.Frame(root, padding=8)
    bottom.pack(fill="x")
    status_var = tk.StringVar()
    ttk.Label(bottom, textvariable=status_var, foreground="#555555").pack(side="left", fill="x", expand=True)

    def options() -> Options:
        try:
            return Options(float(feed_var.get()), float(purge_var.get()), float(unload_var.get()), pa_var.get())
        except ValueError:
            raise ValueError("Feed, purge and unload lengths must be numbers")

    def current_printer() -> Profile | None:
        return next((p for p in store.printers if p.name == printer_var.get()), None)

    def refresh_rows():
        tree.delete(*tree.get_children())
        for i, job in enumerate(state["jobs"]):
            d = describe(job.values)
            bed = d["hot_plate"] or d["textured_plate"] or d["cool_plate"] or d["eng_plate"]
            pa = fmt(d["pa"]) + ("" if d["pa_on"] else " off")
            tags = ("bad",) if check_rrf_name(job.rrf_name) else (() if job.exact else ("generic",))
            tree.insert("", "end", iid=str(i), tags=tags, values=(
                "☑" if job.use else "☐", job.rrf_name, job.profile.name, d["type"],
                f'{fmt(d["nozzle"])}', fmt(bed) if bed else "-", pa))
        chosen = sum(job.use for job in state["jobs"])
        status_var.set(f"{len(state['jobs'])} filaments, {chosen} ticked. "
                       "Click Use to tick, double-click a folder name to rename it.")

    def reload_jobs(*_):
        printer = current_printer()
        state["jobs"] = make_jobs(store, printer, generic_var.get()) if printer else []
        refresh_rows()

    def on_click(event):
        if tree.identify_region(event.x, event.y) != "cell":
            return
        row, col = tree.identify_row(event.y), tree.identify_column(event.x)
        if row and col == "#1":
            job = state["jobs"][int(row)]
            job.use = not job.use
            refresh_rows()
            tree.selection_set(row)

    def on_double(event):
        row, col = tree.identify_row(event.y), tree.identify_column(event.x)
        if not row or col != "#2":
            return
        job = state["jobs"][int(row)]
        x, y, w, h = tree.bbox(row, col)
        entry = ttk.Entry(tree)
        entry.insert(0, job.rrf_name)
        entry.select_range(0, "end")
        entry.place(x=x, y=y, width=w, height=h)
        entry.focus_set()

        def done(_=None):
            job.rrf_name = entry.get().strip()
            entry.destroy()
            refresh_rows()
        entry.bind("<Return>", done)
        entry.bind("<FocusOut>", done)
        entry.bind("<Escape>", lambda _: entry.destroy())

    def ticked_jobs() -> list[FilamentJob] | None:
        printer = current_printer()
        jobs = [job for job in state["jobs"] if job.use]
        if not printer or not jobs:
            messagebox.showinfo("Nothing to do", "Pick a printer and tick at least one filament.")
            return None
        problems = validate(jobs)
        if problems:
            messagebox.showerror("Fix the folder names first", "\n".join(problems))
            return None
        try:
            opt = options()
        except ValueError as exc:
            messagebox.showerror("Check the lengths", str(exc))
            return None
        machine = store.resolve(printer)
        for job in jobs:
            job.files = build_files(job, opt, machine)
        return jobs

    def preview():
        selected = tree.selection()
        if not selected:
            messagebox.showinfo("Preview", "Select a filament row first.")
            return
        job = state["jobs"][int(selected[0])]
        printer = current_printer()
        try:
            opt = options()
        except ValueError as exc:
            messagebox.showerror("Check the lengths", str(exc))
            return
        files = build_files(job, opt, store.resolve(printer))
        win = tk.Toplevel(root)
        win.title(f"/filaments/{job.rrf_name}")
        win.geometry("760x560")
        text = tk.Text(win, wrap="none", font=("Consolas", 10))
        text.pack(fill="both", expand=True)
        for filename, body in files.items():
            text.insert("end", f"===== {filename} =====\n{body}\n")
        text.configure(state="disabled")

    def do_export():
        jobs = ticked_jobs()
        if not jobs:
            return
        out = filedialog.askdirectory(title="Folder for the filaments folder (for example the SD card root)")
        if not out:
            return
        root_dir = filaments_root(Path(out))
        existing = [job.rrf_name for job in jobs if (root_dir / job.rrf_name).exists()]
        if existing and not messagebox.askyesno(
                "Replace files?", "These folders exist and their load.g, unload.g and config.g "
                "will be replaced:\n\n" + "\n".join(existing)):
            return
        written = export(jobs, Path(out))
        status_var.set(f"Wrote {len(written)} files to {root_dir}")
        messagebox.showinfo("Done", f"Wrote {len(jobs)} filament folders to\n{root_dir}")

    def do_upload():
        jobs = ticked_jobs()
        if not jobs:
            return
        machine = store.resolve(current_printer())
        dialog = tk.Toplevel(root)
        dialog.title("Upload to printer")
        dialog.transient(root)
        dialog.grab_set()
        host_var = tk.StringVar(value=machine.get("print_host", ""))
        pass_var = tk.StringVar()
        frame = ttk.Frame(dialog, padding=12)
        frame.pack(fill="both")
        ttk.Label(frame, text="Printer address (Duet, standalone mode):").grid(row=0, column=0, sticky="w")
        ttk.Entry(frame, textvariable=host_var, width=32).grid(row=0, column=1, padx=6, pady=4)
        ttk.Label(frame, text="Board password (blank if none):").grid(row=1, column=0, sticky="w")
        ttk.Entry(frame, textvariable=pass_var, show="*", width=32).grid(row=1, column=1, padx=6, pady=4)
        ttk.Label(frame, text=f"Writes {len(jobs)} folders to 0:/filaments and replaces files with the same names.",
                  foreground="#666666").grid(row=2, column=0, columnspan=2, sticky="w", pady=(6, 0))

        def go():
            host = host_var.get().strip()
            if not host:
                messagebox.showerror("Upload", "Enter the printer address.", parent=dialog)
                return
            dialog.destroy()
            root.config(cursor="watch")
            root.update()
            try:
                count = RrfUploader(host, pass_var.get()).upload(
                    jobs, progress=lambda path: (status_var.set(f"Uploaded {path}"), root.update()))
                status_var.set(f"Uploaded {count} files to {host}")
                messagebox.showinfo("Done", f"Uploaded {len(jobs)} filament folders to {host}.\n"
                                    "Open the Filaments page on the panel to see them.")
            except (OSError, RuntimeError, ValueError) as exc:
                messagebox.showerror("Upload failed", f"{host}: {exc}")
            finally:
                root.config(cursor="")

        buttons = ttk.Frame(frame)
        buttons.grid(row=3, column=0, columnspan=2, sticky="e", pady=(10, 0))
        ttk.Button(buttons, text="Cancel", command=dialog.destroy).pack(side="right")
        ttk.Button(buttons, text="Upload", command=go).pack(side="right", padx=6)

    ttk.Button(bottom, text="Upload to printer..", command=do_upload).pack(side="right")
    ttk.Button(bottom, text="Export to folder..", command=do_export).pack(side="right", padx=6)
    ttk.Button(bottom, text="Preview", command=preview).pack(side="right")

    tree.bind("<Button-1>", on_click)
    tree.bind("<Double-1>", on_double)
    printer_box.bind("<<ComboboxSelected>>", reload_jobs)
    reload_jobs()
    if not printer_names:
        messagebox.showwarning("No printers", f"No FFF printer profiles found in {store.orca_dir / 'user'}.")
    if store.warnings:
        messagebox.showwarning("Some profiles are incomplete", "\n".join(store.warnings[:10]))
    root.mainloop()


# ---------------------------------------------------------------- CLI

def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--orca-dir", type=Path, default=default_orca_dir(), help="OrcaSlicer data folder")
    parser.add_argument("--list-printers", action="store_true", help="list printer profiles and exit")
    parser.add_argument("--printer", help="printer profile name (no GUI)")
    parser.add_argument("--out", type=Path, help="write <out>/filaments/<name>/*.g")
    parser.add_argument("--upload", metavar="HOST", help="upload to a Duet in standalone mode instead of --out")
    parser.add_argument("--password", default="", help="board password for --upload")
    parser.add_argument("--generic", action="store_true", help="include filaments not tied to a printer")
    parser.add_argument("--feed", type=float, default=0.0, help="feed length in mm before purging (default 0)")
    parser.add_argument("--purge", type=float, default=30.0, help="purge length in mm (default 30)")
    parser.add_argument("--unload", type=float, default=80.0, help="unload length in mm (default 80)")
    parser.add_argument("--always-pa", action="store_true", help="write pressure advance even when off")
    args = parser.parse_args(argv)

    try:
        store = ProfileStore(args.orca_dir)
    except FileNotFoundError as exc:
        print(exc, file=sys.stderr)
        return 1

    if args.list_printers:
        for printer in store.printers:
            count = sum(exact for _, _, exact in store.filaments_for(printer, False))
            print(f"{printer.name}  ({count} filaments)")
        return 0

    if not args.printer:
        run_gui(store)
        return 0

    printer = next((p for p in store.printers if p.name == args.printer), None)
    if not printer:
        print(f'No printer profile "{args.printer}". Use --list-printers.', file=sys.stderr)
        return 1
    jobs = [job for job in make_jobs(store, printer, args.generic) if job.use or args.generic]
    if not jobs:
        print(f'No filament profiles for "{printer.name}".', file=sys.stderr)
        return 1
    problems = validate(jobs)
    if problems:
        print("\n".join(problems), file=sys.stderr)
        return 1
    opt = Options(args.feed, args.purge, args.unload, args.always_pa)
    machine = store.resolve(printer)
    for job in jobs:
        job.files = build_files(job, opt, machine)
    for warning in store.warnings:
        print("warning:", warning, file=sys.stderr)

    if args.upload:
        try:
            count = RrfUploader(args.upload, args.password).upload(jobs, progress=lambda p: print("uploaded", p))
        except (OSError, RuntimeError, ValueError) as exc:
            print(f"Upload to {args.upload} failed: {exc}", file=sys.stderr)
            return 1
        print(f"Uploaded {count} files for {len(jobs)} filaments")
    elif args.out:
        written = export(jobs, args.out)
        for job in jobs:
            print(f'{job.rrf_name:<{PANEL_NAME_LIMIT}}  <- {job.profile.name}')
        print(f"Wrote {len(written)} files to {filaments_root(args.out)}")
    else:
        parser.error("give --out or --upload together with --printer")
    return 0


if __name__ == "__main__":
    sys.exit(main())
