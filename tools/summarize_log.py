#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Summarize observed counters without treating different play sessions as a benchmark."""
import argparse
import json
from pathlib import Path
import re

def summarize(path):
    text=Path(path).read_text(errors='replace')
    skip=[int(x) for x in re.findall(r'unready: (\d+) draws',text)]
    modules=[float(x) for x in re.findall(r'gcbe: module .*? in ([0-9.]+) s',text)]
    records=[]
    pattern=r'perf: ([0-9.]+) fps .*?guest thread ([0-9.]+) ms, GX ([0-9.]+) ms .*?GL thread ([0-9.]+) ms, guest idle ([0-9.]+) ms'
    for line,raw in enumerate(text.splitlines(),1):
        m=re.search(pattern,raw)
        if m:records.append(dict(line=line,**dict(zip(('fps','guest_ms','gx_ms','gl_ms','idle_ms'),map(float,m.groups())))))
    return {
      'file':Path(path).name,'perf_intervals':len(records),
      'reported_skipped_draws_sum':sum(skip),'skip_reports':len(skip),
      'gl_thread_shader_link_reports':len(re.findall('Shader linked on',text)),
      'reported_module_translations':len(modules),
      'module_seconds_sum_of_rounded_reports':round(sum(modules),2),
      'maximum_reported_module_seconds':max(modules,default=0),
      'lowest_fps_interval':min(records,key=lambda x:x['fps']) if records else None,
      'largest_guest_cpu_interval':max(records,key=lambda x:x['guest_ms']) if records else None,
      'errors':[x for x in text.splitlines() if re.search(r'ERROR:|WARNING:|failed|unhandled',x,re.I)],
      'normal_exit_zero':'Exit status: 0' in text,
      'limitations':'Counters cover logged intervals only, not necessarily unreported tail frames. No scenes are identified. This is not a paired performance benchmark.'}
if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('logs',nargs='+',type=Path);a=ap.parse_args()
    print(json.dumps([summarize(p) for p in a.logs],indent=2))
