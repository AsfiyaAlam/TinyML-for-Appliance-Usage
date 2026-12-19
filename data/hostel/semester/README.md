# Source history for the hostel event dataset

The [five-minute snapshots](hostel_84days_5min.csv), [schedule](scenario.csv) and [switch log](switch_events.csv) are source records for rebuilding and checking the event stream. Train on [event opportunities](../events/opportunities.csv).

Time runs from 7 September through 29 November 2026 in Asia/Karachi. These are invented teaching weeks. A usually leaves around 07:50 or 09:40 with occasional slot changes. Most workday charging happens during preparation and around the 19:00 return. B often follows a different timetable. C wakes late and can borrow the charger. The student goes home on five weekends. Lighting depends on approximate daylight and who is awake. PIR pulses are simulated from activity, including occasional false triggers. The LDR assumes the room lamp makes the sensor read bright. The simulation cannot establish actual sensor accuracy or identify a person from PIR.

[Scenario](scenario.csv) and the simulated starter in [switch events](switch_events.csv) are for auditing only. Use switch times to reconstruct history and count starts. Exclude source, split, future labels, identity and hidden routine details from model inputs. A missed morning boil is not a positive activation. Evaluate reminders separately from starts. No real heater control is intended.

Regenerate with `python ml/hostel/semester.py` and check with `python ml/hostel/check_semester.py` from the repository root.
