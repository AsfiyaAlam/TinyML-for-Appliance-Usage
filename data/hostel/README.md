# Hostel data

- **Current** — [event-based training rows](events/opportunities.csv), [raw events](events/events.csv) and [data dictionary](events/README.md). Run `python -B ml/hostel/events/package.py` from the project root to export a weekly ZIP on demand.
- **Source** — [semester](semester/README.md) holds the 84-day simulation used by the event builder. Keep the original CSVs here for checksum verification.

Keep future real logs separate from simulation files. The replay folder contains rule examples only.
