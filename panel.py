import tkinter as tk
from tkinter import ttk
import json
import os

PARAMS_PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "params.json")

FIELDS = [
    ("Masse M",     "mass",       0.5,   3.5,   "%.2f"),
    ("Distance",    "distance_s", 10.0,  60.0,  "%.1f"),
    ("Lambda 2D",   "lambda",     0.001, 0.010, "%.4f"),
    ("Step 3D",     "step_3d",    0.005, 0.05,  "%.4f"),
]

def load():
    with open(PARAMS_PATH) as f:
        return json.load(f)

def save(params):
    with open(PARAMS_PATH, "w") as f:
        json.dump(params, f)

def main():
    params = load()

    root = tk.Tk()
    root.title("Paramètres")
    root.resizable(False, False)

    entries = {}
    for i, (label, key, low, high, fmt) in enumerate(FIELDS):
        ttk.Label(root, text=label).grid(row=i, column=0, padx=(20, 8), pady=8, sticky="w")
        ttk.Label(root, text=f"[{low} – {high}]", foreground="gray").grid(row=i, column=1, padx=8, pady=8)
        e = ttk.Entry(root, width=10, justify="right")
        e.insert(0, fmt % params.get(key, 0))
        e.grid(row=i, column=2, padx=(8, 20), pady=8)
        entries[key] = e

    status_var = tk.StringVar()
    ttk.Label(root, textvariable=status_var).grid(row=len(FIELDS), column=0, columnspan=3, pady=(0, 4))

    def validate():
        new = {k: float(entries[k].get()) for k in entries}
        new["max_steps"] = params.get("max_steps", 50000)
        save(new)
        status_var.set("Sauvegardé, pressez R dans la 2D pour recharger")
        root.after(3000, lambda: status_var.set(""))

    ttk.Button(root, text="VALIDER", command=validate).grid(
        row=len(FIELDS) + 1, column=0, columnspan=3, padx=20, pady=(4, 20), sticky="ew")

    root.mainloop()

main()
