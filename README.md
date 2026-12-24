# EMG-Controlled Wireless Robot Car (9-Perceptron + WTA on ESP32)

**Neurocontrol 1 Midterm Project · Universidad Autónoma de Occidente (UAO)**

Real-time **electromyography (EMG)** signal-conditioning pipeline (**full-wave rectification, dynamic P90 amplification, and Fast-Attack/Slow-Release envelope detection**) driving a **9-perceptron + Winner-Take-All (WTA)** neural controller wirelessly on an **ESP32** mobile robot car, paired with a live interactive HTML monitoring dashboard (`PAGINA_EMG_REAL.html`).

## Signal & Control Flow

```mermaid
flowchart LR
    EMG["EMG Biosignal\n(UCI Physical Action / Sensor)"] --> COND["Rectification · Dynamic P90\nFast-Attack / Slow-Release Envelope"]
    COND --> NN["9-Perceptron Layer\n+ Winner-Take-All (WTA)"]
    NN -- "Wireless Control" --> ESP["ESP32 Firmware\n(carrito_emg.ino)"]
    ESP --> MOT["Mobile Robot Chassis"]
    ESP -. "Live Telemetry" .-> UI["PAGINA_EMG_REAL.html"]
```

## Live EMG Monitoring Dashboard

![EMG Dashboard](assets/dashboard_emg_real.png)

---

## License
MIT License — © 2026 Simón Barrera Ruíz.
