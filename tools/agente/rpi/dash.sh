#!/bin/sh
curl -s -m 5 http://127.0.0.1:8080/api/status | python3 -c "
import sys,json
d=json.load(sys.stdin); n={x[\"kind\"]:x for x in d[\"nodes\"]}
w,t=n[\"weight\"],n[\"temp\"]
print(f\"DASH w={w[\"value\"]} w_age={w[\"age_s\"]} w_state={w[\"state\"]} t={t[\"value\"]} t_age={t[\"age_s\"]} t_state={t[\"state\"]}\")"
