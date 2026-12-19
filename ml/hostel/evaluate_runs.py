"""Run from the repository root using the project ML environment. No model writes."""
import sys
from pathlib import Path
import pandas as pd
import numpy as np

sys.path.insert(0, str(Path('ml/hostel').resolve()))
import train

train.load()
out = Path('docs/reports')
ix = train.block(11, 12)
print('Train, calibration, test rows:', len(train.block(1, 9)), len(train.block(10, 10)), len(ix))
metrics = ['accuracy','precision','recall','f1']
runs = []
for seed in (42, 43, 44, 45, 46):
    weights, thresholds, history = train.fit((2, (64,32), True, seed), 10)
    scores = train.predict(train.x[ix], weights)[1]
    rows = train.windows(ix, scores, thresholds)
    if seed == 42:
        reference = pd.read_csv('docs/reports/windows.csv')
        np.testing.assert_array_equal(rows[['tn','fp','fn','tp']], reference[['tn','fp','fn','tp']])
    runs.append(rows.assign(seed=seed, epoch=history['epoch']))
data = pd.concat(runs, ignore_index=True)
data.to_csv(out/'five_runs.csv', index=False)
pooled = data.loc[data.device=='all', ['seed']+metrics].set_index('seed')*100
print(pooled.round(2))
print(pooled.agg(['mean','std']).round(2))
