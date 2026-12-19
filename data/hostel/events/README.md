# Hostel event dataset • 84 days • Asia/Karachi

**Use opportunities.csv for model training.** Use events.csv to inspect or reconstruct the timeline. Each row is triggered by a change or deadline. There is no fixed prediction interval. This is a synthetic representation of one three-person room from 7 September through 29 November 2026.

## One dataset, several views

| File | Use |
|---|---|
| events.csv | Ordered events keyed by event_id. Appliance states start OFF. Manual switch times match the semester log at minute precision. A pulse denotes a detection. No PIR falling edge or measured occupancy was available. |
| opportunities.csv | One prediction opportunity after all events at a timestamp. Links back to event IDs separated by pipes. Each of three future labels has its own eligibility mask. |
| schema.json | Exact 28 numeric inputs in model order, three target names, source hashes and horizon. Use only the input list for X. |
| weekly_counts.csv | Per-week events, opportunities, distinct starts, reachable starts, eligible windows and positive windows. |
| reminder_checks.csv | Separate kettle reminder logic based on planned departure. Never use the outcome of a reminder as a training label for appliance starts. |
| replay/ | Training weeks only. Illustrative rule predictions and their matched, missed, expired or unavailable outcomes. Keep separate from ML training and real observations. |
| live_*_template.csv | Empty contracts for future predictions and explicit human responses. Use a different directory for actual logs. |

The semester simulation was replayed in a temporary folder with the original seeds. All three original source CSVs matched byte for byte. This recovers the simulated PIR seconds and daylight transitions that were aggregated in the old five-minute view. The 432 manual starts and 431 stops retain the original shared charger, variable light use, kettle sessions, different class slots, late sleeper, trips home and roommate borrowing. The last light session extends past the recording. No artificial OFF was added. The original simulation does not distinguish web from button commands. Actor identity, actual departure, actual return and future absences are excluded from inputs.

## Prediction contract

Trigger after a switch, a change in digital darkness, the first motion pulse after at least five quiet minutes, 20 minutes without a pulse, or an RTC deadline. Pulses during a burst update motion features. Inactivity means no recent pulse, not proof of vacancy. No decisions at initialization or when all channels are ON. The RTC checks 110, 50 and 20 minutes before planned class departure plus 18:30 every day, even during trips. Timetable information is assumed configured before each day. The two assumed departure times are 07:50 and 09:40. The device will need this input to use this feature set.

For device d, the target is 1 for an OFF-to-ON start strictly after the trigger and at most 60 minutes later, 0 for a complete negative window, and blank when already ON or the window reaches the next weekly boundary. A switch at prediction time cannot predict itself. Mask blank cells separately per output. Drop the 56 rows without any eligible target when fitting. They remain in the timeline for audit. Keep all negatives. A later start may appear in several positive windows. Match at most once per appliance start in event evaluation.

The first Monday at 06:00, a scheduled check precedes light ON at 06:04 and charger ON at 06:12. The kettle target is 0. At 06:04, the light target becomes blank because it is already ON. At 07:30, the reminder check is due because there was no morning kettle use. A forgotten kettle stays a negative observation for activation learning.

## Inputs

- Sine/cosine of time and weekday, weekend flag, class day, departure proximity increasing linearly from 0 three hours before departure to 1 at departure and 0 afterward, and a kettle start since 04:00 today.
- Digital darkness, motion age capped at two hours and divided by that cap, 15-minute pulse count clipped at ten and divided by ten, resumed motion flag, and completed calendar days capped at seven and divided by seven.
- For each device, current ON flag, last start and stop ages capped at one day and divided by one day, starts over the past day capped at five and divided by five, and fraction of up to seven available prior days with a start in the corresponding following hour. Unknown ages default to one. Empty history frequency defaults to zero.

## Seven-day laptop retraining

Each week is Monday to Sunday. Weeks 1–8 train, 9–10 validate, 11–12 test. Fit transformations on training weeks only. Preserve chronology. At a weekly cutoff, include only matured labels. Carry history across boundaries but never future outcomes. For adaptation experiments inside training, evaluate the deployed version on each new week before updating it. Seven days is an evaluation cadence. Limited feedback may justify retaining the previous weights.

In replay, the example rules recommend light on resumed motion in darkness, charging on a charge or evening check, and kettle on the 50-minute check without a morning start. Each channel must be OFF and has a one-hour cooldown. A later start can match once. Expired means no match by expiry. A manual start with an opportunity but no alert is missed. A start without an opportunity is separate. Neither a match nor an expiry establishes consent. Actual overrides require a user explicitly reversing a linked automatic indicator action. Normal OFF events do not qualify. No such automatic actions or human feedback occurred in the source. Explicit feedback handling is tested with isolated fixtures. No model scores or human responses were invented.

The ESP32 uses the hostel inputs, but the condensed diagnostic log alone does not implement the full feedback contract. Real retraining requires matching hostel event records, a configured timetable, versioned inference logs, explicit responses and exclusion of unknown logging coverage. Use reminders only for the kettle. A recorded switch cannot verify that water boiled.

## Reproduce

From the repository root run the following with the existing Python, NumPy and pandas environment.

~~~bash
python -B ml/hostel/events/build.py
python -B ml/hostel/events/replay.py
python -B ml/hostel/events/verify.py
python -B ml/hostel/events/package.py
~~~
