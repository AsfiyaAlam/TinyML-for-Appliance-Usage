"""Training weeks only. Demonstrate feedback accounting without inventing human preferences."""
from collections import Counter
from build import DEVICES, OUT, WEEK, H, read, seconds, stamp, write

VERSION = "illustrative_rules_v1"
PRED_FIELDS = ["prediction_id","opportunity_id","timestamp","expires_at","appliance",
               "recommended","model_version","data_source"]
FEEDBACK_FIELDS = ["timestamp","appliance","outcome","prediction_id","event_id",
                   "action_id","response_seconds","model_version","data_source"]


def predict(rows):
    """Example binary policy for log replay. Reads no targets and no future events."""
    cooldown = dict.fromkeys(DEVICES,0)
    decisions=[]
    for row in rows:
        t=seconds(row["timestamp"])
        triggers=row["trigger"].split("|")
        flags={
            "light": row["ldr_dark"]=="1" and "motion_resumed" in triggers,
            "charger": "charge_check" in triggers or "evening_check" in triggers,
            "kettle": "morning_check" in triggers and row["kettle_used_since_0400"]=="0",
        }
        for d in DEVICES:
            if row[d+"_on"]=="1":
                continue
            issue=flags[d] and t>=cooldown[d]
            if issue:
                cooldown[d]=t+H
            decisions.append(dict(prediction_id=f"R{len(decisions)+1:06}",
                 opportunity_id=row["opportunity_id"],timestamp=row["timestamp"],
                 expires_at=row["expires_at"],appliance=d,recommended=int(issue),
                 model_version=VERSION,data_source="synthetic_rule_replay"))
    return decisions


def outcomes(events,decisions,cutoff):
    """Each recommendation and start can be matched once. No same-time credit."""
    results=[]
    for d in DEVICES:
        starts=[e for e in events if e["event_type"]=="manual_on" and e["appliance"]==d
                and seconds(e["timestamp"])<cutoff]
        preds=[p for p in decisions if p["appliance"]==d and seconds(p["timestamp"])<cutoff]
        used=set()
        def record(t,kind,p=None,e=None):
            results.append(dict(timestamp=stamp(t),appliance=d,outcome=kind,
                prediction_id=p["prediction_id"] if p else "",event_id=e["event_id"] if e else "",
                action_id="",response_seconds=t-seconds(p["timestamp"]) if p and e else "",
                model_version=VERSION,data_source="synthetic_rule_replay"))
        k=0
        for e in starts:
            t=seconds(e["timestamp"])
            while k<len(preds) and seconds(preds[k]["timestamp"])<t:
                k+=1
            candidates=[]
            for j in range(k-1,-1,-1):
                p=preds[j]
                if seconds(p["expires_at"])<t:
                    break
                candidates.append(p)
            hit=next((p for p in candidates if int(p["recommended"]) and p["prediction_id"] not in used),None)
            if hit:
                used.add(hit["prediction_id"])
                record(t,"matched",hit,e)
            elif candidates:
                record(t,"missed_activation",candidates[0],e)
            else:
                record(t,"no_opportunity",None,e)
        for p in preds:
            if int(p["recommended"]) and p["prediction_id"] not in used:
                exp=seconds(p["expires_at"])
                if exp<cutoff:
                    record(exp,"expired",p)
                else:
                    record(cutoff,"unresolved",p)
    return sorted(results,key=lambda r:r["timestamp"])


def explicit_feedback(action,event):
    """Transform only linked, explicit feedback. Ordinary OFF edges are never overrides."""
    if (event.get("action_id")!=action["action_id"] or not action["action_id"]
        or event["appliance"]!=action["appliance"] or event["source"] not in ("button","web")):
        raise ValueError("Unlinked user response")
    elapsed=seconds(event["timestamp"])-seconds(action["timestamp"])
    if elapsed<0:
        raise ValueError("Response precedes action")
    kind=event["event_type"]
    if kind=="override":
        if action["type"]!="indicator_auto" or event["value"]==action["value"]:
            raise ValueError("Override requires an explicit reversal of an automatic indicator action")
    elif kind not in ("accepted","rejected") or action["type"]!="recommendation":
        raise ValueError("Missing explicit recommendation response")
    return dict(timestamp=event["timestamp"],appliance=action["appliance"],outcome=kind,
                prediction_id=action["prediction_id"],event_id=event["event_id"],action_id=action["action_id"],
                response_seconds=elapsed,model_version=action["model_version"],data_source=event["data_source"])


def main():
    demo=OUT/"replay"
    demo.mkdir(exist_ok=True)
    opportunities=[r for r in read(OUT/"opportunities.csv") if r["split"]=="train"]
    decisions=predict(opportunities)
    feedback=outcomes(read(OUT/"events.csv"),decisions,8*WEEK)
    write(demo/"predictions.csv",decisions,PRED_FIELDS)
    write(demo/"feedback.csv",feedback,FEEDBACK_FIELDS)
    write(OUT/"live_predictions_template.csv",[],PRED_FIELDS+["score","threshold","action_id"])
    write(OUT/"live_feedback_template.csv",[],FEEDBACK_FIELDS)
    print(Counter(r["outcome"] for r in feedback))


if __name__=="__main__":
    main()
