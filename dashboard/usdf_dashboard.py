#!/usr/bin/env python3
"""USDF desktop dashboard - UART frontend for the existing STM32 CLI."""
import re
import threading
import csv
import tkinter as tk
from tkinter import ttk, messagebox
from datetime import datetime

try:
    import serial
    from serial.tools import list_ports
except ImportError:
    serial = None
    list_ports = None

BG = "#0b1220"; PANEL = "#121d2e"; PANEL2 = "#17263a"
FG = "#e5edf7"; MUTED = "#91a4bd"; ACCENT = "#49b5ff"
GREEN = "#39d98a"; RED = "#ff647c"; AMBER = "#ffc857"

class USDFDashboard:
    def __init__(self, root):
        self.root = root
        self.root.title("USDF • Universal Sensor Driver Framework")
        self.root.geometry("1280x900")
        self.root.minsize(1050, 760)
        self.root.configure(bg=BG)
        self.ser = None
        self.reader_stop = threading.Event()
        self.rx_thread = None
        self.rx_text = ""
        self.sensor_labels = {}
        self.sensor_vars = {}
        self.records = []
        self.active_command = ""
        self.last_recorded_response = ""
        self.command_view = None
        self.command_view_text = None
        self._build()
        self.refresh_ports()
        self.root.protocol("WM_DELETE_WINDOW", self.close)

    def _build(self):
        style = ttk.Style()
        try: style.theme_use("clam")
        except tk.TclError: pass
        style.configure("TCombobox", fieldbackground=PANEL2, background=PANEL2, foreground=FG)
        style.configure("TButton", padding=7)
        header = tk.Frame(self.root, bg=BG); header.pack(fill="x", padx=20, pady=(18,10))
        tk.Label(header, text="USDF", fg=ACCENT, bg=BG, font=("Segoe UI", 25, "bold")).pack(side="left")
        tk.Label(header, text=" UNIVERSAL SENSOR DRIVER FRAMEWORK  /  LIVE CONSOLE",
                 fg=MUTED, bg=BG, font=("Segoe UI", 10)).pack(side="left", padx=12, pady=(12,0))
        conn = tk.Frame(self.root, bg=PANEL, padx=14, pady=12); conn.pack(fill="x", padx=20)
        tk.Label(conn, text="SERIAL PORT", bg=PANEL, fg=MUTED).pack(side="left")
        self.port = tk.StringVar()
        self.port_map = {}
        self.port_combo = ttk.Combobox(conn, textvariable=self.port, width=42, state="readonly")
        self.port_combo.pack(side="left", padx=8)
        tk.Button(conn, text="↻", command=self.refresh_ports, bg=PANEL2, fg=FG, relief="flat").pack(side="left")
        tk.Label(conn, text="BAUD", bg=PANEL, fg=MUTED).pack(side="left", padx=(18,5))
        self.baud = tk.StringVar(value="9600")
        ttk.Combobox(conn, textvariable=self.baud, values=["9600","115200"], width=10, state="readonly").pack(side="left")
        self.connect_btn = tk.Button(conn, text="Connect", command=self.toggle_connection, bg=ACCENT, fg="#06111d", relief="flat", font=("Segoe UI",10,"bold"), padx=16)
        self.connect_btn.pack(side="left", padx=14)
        self.link_label = tk.Label(conn, text="● DISCONNECTED", bg=PANEL, fg=RED, font=("Segoe UI",10,"bold"))
        self.link_label.pack(side="right")

        overview=tk.Frame(self.root,bg=PANEL,padx=16,pady=12); overview.pack(fill="x", padx=20, pady=14)
        tk.Label(overview,text="DEVICE OVERVIEW  •  SENSOR AVAILABILITY  •  MAINTENANCE & RECORDS",
                 bg=PANEL,fg=FG,font=("Segoe UI",11,"bold")).pack(anchor="w")
        tk.Label(overview,text="Sensor measurements are shown in the activity/record area when firmware returns them. No oversized blank metric tiles.",
                 bg=PANEL,fg=MUTED,font=("Segoe UI",9)).pack(anchor="w",pady=(5,0))

        middle=tk.Frame(self.root,bg=BG); middle.pack(fill="x",padx=20,pady=(0,12))
        sensor_panel=tk.Frame(middle,bg=PANEL,padx=14,pady=12); sensor_panel.pack(side="left",fill="both",expand=True,padx=(5,8))
        tk.Label(sensor_panel,text="SENSOR REGISTRY",bg=PANEL,fg=FG,font=("Segoe UI",11,"bold")).pack(anchor="w")
        self.sensor_vars={}
        for name in ("BMP280","MPU6050","INA219"):
            row=tk.Frame(sensor_panel,bg=PANEL); row.pack(fill="x",pady=5)
            tk.Label(row,text=name,bg=PANEL,fg=MUTED,width=12,anchor="w").pack(side="left")
            v=tk.StringVar(value="UNKNOWN"); self.sensor_vars[name]=v
            status_label=tk.Label(row,textvariable=v,bg=PANEL,fg=AMBER,font=("Segoe UI",10,"bold")); status_label.pack(side="left"); self.sensor_labels[name]=status_label
        cmd_panel=tk.Frame(middle,bg=PANEL,padx=14,pady=12); cmd_panel.pack(side="left",fill="both",expand=True,padx=(8,5))
        tk.Label(cmd_panel,text="QUICK ACTIONS",bg=PANEL,fg=FG,font=("Segoe UI",11,"bold")).pack(anchor="w")
        grid=tk.Frame(cmd_panel,bg=PANEL); grid.pack(fill="x",pady=8)
        actions=[("Sensors","sensors"),("System status","status"),("Health","health"),("Read BMP280","read bmp280"),("Read MPU6050","read mpu6050"),("Logger status","logger status"),("Help","help")]
        for i,(label,cmd) in enumerate(actions):
            tk.Button(grid,text=label,command=lambda c=cmd,l=label:self.run_action(l,c),bg=PANEL2,fg=FG,relief="flat",activebackground=ACCENT).grid(row=i//3,column=i%3,sticky="ew",padx=4,pady=4)
        for c in range(3): grid.columnconfigure(c,weight=1)

        records=tk.Frame(self.root,bg=PANEL,padx=12,pady=10); records.pack(fill="x",padx=25,pady=(0,10))
        rec_head=tk.Frame(records,bg=PANEL); rec_head.pack(fill="x")
        tk.Label(rec_head,text="MAINTENANCE & EVENT RECORDS",bg=PANEL,fg=FG,font=("Segoe UI",11,"bold")).pack(side="left")
        tk.Button(rec_head,text="Export CSV",command=self.export_records,bg=PANEL2,fg=FG,relief="flat").pack(side="right")
        tk.Button(rec_head,text="Clear records",command=self.clear_records,bg=PANEL2,fg=FG,relief="flat").pack(side="right",padx=6)
        form=tk.Frame(records,bg=PANEL); form.pack(fill="x",pady=8)
        self.record_type=tk.StringVar(value="Maintenance")
        ttk.Combobox(form,textvariable=self.record_type,values=["Maintenance","Inspection","Sensor test","Calibration","Issue","Note"],width=15,state="readonly").pack(side="left")
        self.record_note=tk.StringVar()
        tk.Entry(form,textvariable=self.record_note,bg=PANEL2,fg=FG,insertbackground=FG,relief="flat").pack(side="left",fill="x",expand=True,padx=8,ipady=7)
        tk.Button(form,text="Add record",command=self.add_record,bg=ACCENT,fg="#06111d",relief="flat").pack(side="left")
        self.records_tree=ttk.Treeview(records,columns=("time","type","detail"),show="headings",height=4)
        for col,title,width in [("time","Timestamp",155),("type","Type",115),("detail","Record / response",650)]:
            self.records_tree.heading(col,text=title); self.records_tree.column(col,width=width,anchor="w")
        self.records_tree.pack(fill="x")
        console_frame=tk.Frame(self.root,bg=PANEL,padx=12,pady=10); console_frame.pack(fill="both",expand=True,padx=25,pady=(0,18))
        top=tk.Frame(console_frame,bg=PANEL); top.pack(fill="x")
        tk.Label(top,text="UART CONSOLE",bg=PANEL,fg=FG,font=("Segoe UI",11,"bold")).pack(side="left")
        tk.Button(top,text="Clear",command=self.clear_console,bg=PANEL2,fg=FG,relief="flat").pack(side="right")
        self.console=tk.Text(console_frame,bg="#07101c",fg="#c8d8e9",insertbackground=FG,relief="flat",font=("Consolas",10),height=14,wrap="word")
        self.console.pack(fill="both",expand=True,pady=8)
        entryrow=tk.Frame(console_frame,bg=PANEL); entryrow.pack(fill="x")
        self.command=tk.StringVar()
        ent=tk.Entry(entryrow,textvariable=self.command,bg=PANEL2,fg=FG,insertbackground=FG,relief="flat",font=("Consolas",11))
        ent.pack(side="left",fill="x",expand=True,ipady=8); ent.bind("<Return>",lambda e:self.send_command(self.command.get(),clear=True))
        tk.Button(entryrow,text="Send command",command=lambda:self.send_command(self.command.get(),clear=True),bg=ACCENT,fg="#06111d",relief="flat").pack(side="left",padx=8)
        self.append("Dashboard ready. Integrated sensor registry, command actions, and maintenance/event records. Close VS Code Serial Monitor first (COM port is exclusive).\n")

    def refresh_ports(self):
        if list_ports is None: return
        entries=list(list_ports.comports())
        self.port_map={f"{p.device} — {p.description}":p.device for p in entries}
        labels=list(self.port_map)
        current_device=self.port_map.get(self.port.get(), self.port.get())
        self.port_combo["values"]=labels
        selected=next((label for label,device in self.port_map.items() if device==current_device), "")
        if labels and (not selected or self.port.get() not in labels): self.port.set(selected or labels[0])

    def toggle_connection(self):
        if self.ser:
            self.disconnect(); return
        if serial is None:
            messagebox.showerror("Dependency missing","Install dependencies using: python -m pip install -r requirements.txt")
            return
        selected=self.port.get()
        port=self.port_map.get(selected, selected.split(" — ",1)[0])
        if not port:
            messagebox.showwarning("Select port","Choose the CP210x COM port."); return
        try:
            self.ser=serial.Serial(port,int(self.baud.get()),timeout=0.2,write_timeout=1)
        except Exception as e:
            messagebox.showerror("Serial connection failed",str(e)); return
        self.reader_stop.clear()
        self.rx_thread=threading.Thread(target=self.reader,daemon=True); self.rx_thread.start()
        self.connect_btn.config(text="Disconnect",bg=RED,fg="#21060c")
        description=next((p.description for p in list_ports.comports() if p.device==port),"Serial device") if list_ports else "Serial device"
        self.link_label.config(text=f"● CONNECTED  {port} • {description}",fg=GREEN)
        self.append(f"\n[Connected {port} @ {self.baud.get()}]\n")
        self.root.after(350,lambda:self.send_command("help"))
        self.root.after(650,lambda:self.send_command("sensors"))
        self.root.after(900,lambda:self.send_command("status"))

    def disconnect(self):
        self.reader_stop.set()
        try:
            if self.ser: self.ser.close()
        except Exception: pass
        self.ser=None
        self.connect_btn.config(text="Connect",bg=ACCENT,fg="#06111d")
        self.link_label.config(text="● DISCONNECTED",fg=RED)
        self.append("\n[Disconnected]\n")

    def reader(self):
        while not self.reader_stop.is_set():
            try:
                if not self.ser: break
                data=self.ser.read(512)
                if data:
                    text=data.decode("utf-8",errors="replace")
                    self.root.after(0,self.receive,text)
            except Exception as e:
                self.root.after(0,self.append,f"\n[Serial read error: {e}]\n")
                break

    def receive(self,text):
        self.rx_text += text
        self.append(text)
        if self.command_view_text is not None:
            try:
                self.command_view_text.insert("end", text)
                self.command_view_text.see("end")
            except tk.TclError:
                self.command_view_text = None
        self.parse_metrics(self.rx_text[-5000:])
        # Keep response audit trail in the same dashboard (one record per received chunk
        # for an active command; console remains the full raw UART transcript).
        if self.active_command and text.strip():
            clean=re.sub(r"[\\r\\n]+"," | ",text).strip(" |")
            if clean and clean != self.last_recorded_response:
                self.add_record(auto_type="UART response",auto_note=f"{self.active_command}: {clean[:240]}")
                self.last_recorded_response=clean
            if "sensor>" in text.lower():
                self.active_command=""

    def run_action(self, label, command):
        # Keep every action in the same dashboard; no detached popup windows.
        self.active_command = command
        self.append(f"\\n[Action] {label}\\n")
        self.send_command(command)
        self.add_record(auto_type="Sensor test" if command.startswith("read ") else "Command",
                        auto_note=f"Requested: {command}")

    def add_record(self, auto_type=None, auto_note=None):
        kind = auto_type or self.record_type.get()
        note = auto_note or self.record_note.get().strip()
        if not note:
            messagebox.showinfo("Record required","Enter a maintenance note or event detail.")
            return
        stamp=datetime.now().strftime("%Y-%m-%d %H:%M:%S")
        self.records.append((stamp,kind,note))
        self.records_tree.insert("", "end", values=(stamp,kind,note))
        if not auto_note:
            self.record_note.set("")

    def export_records(self):
        from tkinter import filedialog
        path=filedialog.asksaveasfilename(title="Export USDF records",defaultextension=".csv",
             filetypes=[("CSV files","*.csv")],initialfile="usdf_maintenance_records.csv")
        if not path:return
        try:
            with open(path,"w",newline="",encoding="utf-8-sig") as f:
                w=csv.writer(f); w.writerow(["Timestamp","Type","Record"]); w.writerows(self.records)
            messagebox.showinfo("Export complete",f"Saved {len(self.records)} records.")
        except Exception as e: messagebox.showerror("Export failed",str(e))

    def clear_records(self):
        if not self.records:return
        if messagebox.askyesno("Clear records","Delete all records from this dashboard session?"):
            self.records.clear()
            for item in self.records_tree.get_children(): self.records_tree.delete(item)

    def parse_metrics(self, s):
        """Parse registry output robustly, including fragmented UART chunks."""
        status_map = {
            "READY": ("AVAILABLE", GREEN), "OK": ("AVAILABLE", GREEN),
            "AVAILABLE": ("AVAILABLE", GREEN),
            "NOT_FOUND": ("NOT DETECTED", RED), "NOT DETECTED": ("NOT DETECTED", RED),
            "FAIL": ("FAULT", RED), "FAILED": ("FAULT", RED), "ERROR": ("FAULT", RED),
            "UNKNOWN": ("UNKNOWN", AMBER), "NOT_INITIALIZED": ("NOT INITIALIZED", AMBER),
        }
        # Normalize CR/LF and search each sensor line anywhere in the received
        # transcript. The previous implementation's regex used escaped slashes
        # literally and also expected a section header that can be chunk-split.
        normalized = s.replace("\r", "\n")
        for sensor in ("BMP280", "MPU6050", "INA219"):
            pattern = r"(?im)^\s*" + re.escape(sensor) + r"\s*[:|]\s*([A-Z_ ]+)\s*$"
            m = re.search(pattern, normalized)
            if not m:
                continue
            token = m.group(1).strip().upper()
            # Firmware response status on the same line; reject unmatched phrases.
            if token not in status_map:
                continue
            display, color = status_map[token]
            self.sensor_vars[sensor].set(display)
            lbl = self.sensor_labels.get(sensor)
            if lbl:
                lbl.config(fg=color)

    def send_command(self,cmd,clear=False):
        cmd=cmd.strip()
        if not cmd:return
        if not self.ser or not self.ser.is_open:
            messagebox.showinfo("Not connected","Connect to the STM32 serial port first."); return
        try:
            self.ser.write((cmd+"\r\n").encode("ascii",errors="ignore"))
            self.append(f"\n> {cmd}\n")
            if clear:self.command.set("")
        except Exception as e: messagebox.showerror("Send failed",str(e))

    def append(self,text):
        self.console.insert("end",text); self.console.see("end")

    def clear_console(self):
        self.console.delete("1.0","end")

    def close(self):
        self.disconnect(); self.root.destroy()

if __name__=="__main__":
    root=tk.Tk()
    app=USDFDashboard(root)
    root.mainloop()
