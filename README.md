# TinyML for Appliances Usage (IoT)

An ESP32-WROOM-32 predicts which of three appliances in a shared hostel room will start in the next hour. A single neural network produces separate scores for the **light**, **charger** and **kettle**. All three appliances are represented by manually controlled low-voltage LEDs.

[Dataset](data/hostel/events/README.md) · [Model configuration](ml/hostel/model/config.json) · [Training code](ml/hostel/train.py)

## Try it on a laptop

Run these commands from the project root on Ubuntu. The project was tested with Python 3.14. The local preview uses simulated sensors and the exported model. It does not require a board.

```bash
python3 -m venv .iai_project
source .iai_project/bin/activate
python -m pip install -r ml/hostel/requirements.txt
python -B firmware/tests/preview.py
```

Open [the local dashboard](http://127.0.0.1:8765) and enter `DEMO` for the laptop preview. Stop the server with Ctrl+C. The preview emulates the board check in Python.

In **Time simulator**, choose a time, set Light to **Force OFF**, and check its next-hour score. This models a missed start. **Auto** restores the generated routine. When an override is active, the dashboard hides outcome comparisons because there is no known result for that case.

## Build for the ESP32

Install Git and a C++ compiler on the laptop. In the activated Python environment, run the following commands. The first PlatformIO build downloads the toolchain and the pinned TensorFlow Lite Micro library.

```bash
python -m pip install -r requirements.txt
pio run -e dashboard
```

Use only low-voltage LED indicators with individual series resistors. The light, charger and kettle use LED pins 25, 26 and 33 and button pins 18, 19 and 23 respectively. The PIR uses GPIO 27, the digital LDR uses GPIO 34 and the RTC uses SDA 21 and SCL 22.

With the serial monitor closed, upload with `pio run -e dashboard -t upload`. Then run `pio device monitor -e dashboard -b 115200` and send `?` for the connection details. The default build creates a private hotspot and generates credentials available through USB Serial at 115200 baud. External Wi-Fi is optional. Keep your credentials, firmware binaries and room logs private.

On the board, **Live room** displays real sensor readings and forecasts. **Check on ESP32** compares browser and board predictions for simulated inputs without operating the LEDs. The device performs live inference locally. Training runs on the laptop.

## Model and results

The project uses a synthetic 84-day routine for three roommates. The 12,640 events produced 5,951 prediction opportunities, including 5,895 rows with at least one eligible label. Training uses weeks 1–9, calibration uses week 10, and evaluation uses weeks 11–12.

The model uses 28 inputs, a fixed 68-unit feature layer, two trainable hidden layers with 64 and 32 units, and three sigmoid outputs. The float32 model occupies 35,480 bytes.

| Synthetic prediction windows | Accuracy | Precision | Recall | F1 |
|---|---:|---:|---:|---:|
| Selected model | 93.47% | 89.50% | 58.06% | 70.43% |
| Five runs, mean ± sample SD | 93.01 ± 0.41% | 87.19 ± 2.56% | 56.13 ± 3.50% | 68.22 ± 2.50% |

The selected model anticipated 45 of 76 distinct starts with nine false alerts after applying the cooldown. Kettle starts were the hardest to predict. These synthetic test weeks were reused during development. Real-room accuracy and energy savings remain unmeasured.

## Repository map

| Directory | Contents |
|---|---|
| [data/hostel](data/hostel/) | Event data, labelled opportunities, source simulation and schema |
| [firmware](firmware/) | PlatformIO entry points, embedded dashboard, model runtime, tests and clock utility |
| [ml/hostel](ml/hostel/) | Data generation, training, export, evaluation and [frozen model](ml/hostel/model/) |

## Verify the release

After installing both sets of dependencies and building the dashboard, run these checks from the repository root.

```bash
python -B firmware/tests/replay.py
bash firmware/tests/test.sh
```

The replay compares the firmware feature builder with all 5,951 stored opportunities. The full audit additionally requires the local report files and checksum manifests in `docs/reports/`, which are excluded from Git.
