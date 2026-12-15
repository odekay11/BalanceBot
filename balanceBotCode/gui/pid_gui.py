#!/usr/bin/env python3
"""Small window for setting the balance bot's PID gains over MQTT."""
import argparse
import queue
import tkinter as tk
from tkinter import ttk

import paho.mqtt.client as mqtt

from protocol import (TOPIC_SET, TOPIC_STATE, TOPIC_STATUS, format_gains,
                      gains_match, parse_gains)

NAMES = ("Kp", "Ki", "Kd")


class App:
    def __init__(self, root, host, port):
        self.root = root
        self.host = host
        self.events = queue.Queue()  # MQTT thread -> Tk thread
        self.connected = False
        self.online = False
        self.robot = None   # gains the robot last reported
        self.sent = None    # gains most recently sent
        self.edited = False

        root.title("BalanceBot PID")
        root.resizable(False, False)
        frame = ttk.Frame(root, padding=16)
        frame.grid()

        self.entries = []
        for row, name in enumerate(NAMES):
            ttk.Label(frame, text=name).grid(row=row, column=0, padx=(0, 8), pady=2)
            entry = ttk.Entry(frame, width=12)
            entry.insert(0, "0")
            entry.grid(row=row, column=1, pady=2)
            entry.bind("<Return>", lambda _event: self.send())
            entry.bind("<Key>", lambda _event: setattr(self, "edited", True))
            self.entries.append(entry)

        self.button = ttk.Button(frame, text="Send", command=self.send, state="disabled")
        self.button.grid(row=0, column=2, rowspan=3, padx=(12, 0), sticky="ns")
        self.robot_label = ttk.Label(frame, width=40)
        self.robot_label.grid(row=3, column=0, columnspan=3, sticky="w", pady=(12, 0))
        self.status_label = ttk.Label(frame, width=40, wraplength=300)
        self.status_label.grid(row=4, column=0, columnspan=3, sticky="w")

        self.client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
        self.client.on_connect = self.on_connect
        self.client.on_disconnect = lambda *_: self.events.put(("disconnected", ""))
        self.client.on_message = self.on_message
        self.client.connect_async(host, port)
        self.client.loop_start()  # also retries if the broker isn't up yet

        self.refresh(f"Connecting to broker at {host}...")
        self.poll()

    # --- called on the MQTT thread ---
    def on_connect(self, client, _userdata, _flags, reason_code, _properties):
        if reason_code.is_failure:
            self.events.put(("disconnected", ""))
            return
        client.subscribe([(TOPIC_SET, 1), (TOPIC_STATE, 1), (TOPIC_STATUS, 1)])
        self.events.put(("connected", ""))

    def on_message(self, _client, _userdata, message):
        self.events.put((message.topic, message.payload.decode(errors="replace")))

    # --- called on the Tk thread ---
    def poll(self):
        while not self.events.empty():
            self.handle(*self.events.get())
        self.root.after(100, self.poll)

    def handle(self, event, payload):
        note = None
        if event == "connected":
            self.connected = True
            note = "Connected to broker"
        elif event == "disconnected":
            self.connected = self.online = False
            note = f"No broker at {self.host}, retrying..."
        elif event == TOPIC_STATUS:
            self.online = payload == "online"
        elif event in (TOPIC_SET, TOPIC_STATE):
            try:
                gains = parse_gains(payload)
            except ValueError:
                return
            if event == TOPIC_STATE:
                self.robot = gains
            elif not self.edited:  # show the last values sent, even by an earlier run
                self.fill(gains)
        self.refresh(note)

    def fill(self, gains):
        for entry, value in zip(self.entries, gains):
            entry.delete(0, "end")
            entry.insert(0, f"{value:.7g}")

    def send(self):
        if not self.connected:
            return
        try:
            gains = parse_gains(",".join(e.get() for e in self.entries))
        except ValueError:
            self.refresh("Enter a number (0 or more) in all three boxes")
            return
        self.sent = gains
        self.client.publish(TOPIC_SET, format_gains(gains), qos=1, retain=True)
        self.refresh("Sent" if self.online else "Saved, robot will get it when it connects")

    def refresh(self, note=None):
        self.button.config(state="normal" if self.connected else "disabled")
        if not (self.connected and self.online):
            robot = "Robot: offline"
        elif self.robot is None:
            robot = "Robot: online"
        else:
            tick = " ✓" if self.sent and gains_match(self.sent, self.robot) else ""
            robot = "Robot: " + " / ".join(f"{v:.7g}" for v in self.robot) + tick
        self.robot_label.config(text=robot)
        if note is not None:
            self.status_label.config(text=note)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--host", default="localhost", help="MQTT broker address")
    parser.add_argument("--port", type=int, default=1883)
    args = parser.parse_args()

    root = tk.Tk()
    app = App(root, args.host, args.port)
    root.mainloop()
    app.client.loop_stop()


if __name__ == "__main__":
    main()
