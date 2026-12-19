"""Render the report figures using Python with Matplotlib and pandas."""
from pathlib import Path
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
import pandas as pd

root=Path(__file__).resolve().parents[2]/'docs'
navy,teal,orange='#153451','#00756F','#AC4829'
plt.rcParams.update({'text.color':navy,'font.size':11,'font.family':'DejaVu Sans'})
df=pd.read_csv(root/'reports/five_runs.csv')
fig,ax=plt.subplots(figsize=(8,2.5))
for i,(key,label) in enumerate(zip(['accuracy','precision','recall','f1'],['Accuracy','Precision','Recall','F1'])):
    a=df.loc[df.device=='all',key]*100
    y=3-i
    color=orange if i==2 else teal
    ax.barh(y,a.mean(),height=.54,color=color,xerr=a.std(),capsize=4,error_kw={'ecolor':navy,'lw':1.4})
    ax.text(-2,y,label,ha='right',va='center',weight='bold')
    ax.text(101,y,f'{a.mean():.2f} ± {a.std():.2f}%',va='center',fontsize=10)
ax.set(xlim=(-25,133),ylim=(-.6,3.65))
ax.axis('off')
fig.tight_layout(pad=.1)
fig.savefig(root/'images/performance.png',dpi=230)
plt.close()
fig,ax=plt.subplots(figsize=(9,3.2))
ax.set(xlim=(0,9),ylim=(0,3.2))
ax.axis('off')
for y,title,color,boxes in [(2.12,'LAPTOP   /   Training and evaluation',navy,['Synthetic\nevents','28 features\n+ labels','Train and\nvalidate','Export float32\nmodel']),(.36,'ESP32   /   Live prediction',teal,['Sensors, time\n+ switches','Build 28\nfeatures','MLP predicts\nthree scores','Web dashboard\n+ flash log'])]:
    ax.text(.05,y+.78,title,weight='bold',color=color,fontsize=12)
    for i,s in enumerate(boxes):
        x=1.02+2.31*i
        ax.add_patch(plt.Rectangle((x-.96,y-.27),1.92,.86,color=color))
        ax.text(x,y+.15,s,ha='center',va='center',color='white',fontsize=11)
        if i<3:ax.annotate('',(x+1.36,y+.15),(x+.94,y+.15),arrowprops=dict(arrowstyle='->',color=navy,lw=1.6))
ax.annotate('',(5.64,.95),(7.95,1.86),arrowprops=dict(arrowstyle='->',color=orange,lw=2))
ax.text(7.18,1.15,'Deploy once',fontsize=10,color=orange)
fig.tight_layout(pad=.1)
fig.savefig(root/'images/architecture.png',dpi=220)
