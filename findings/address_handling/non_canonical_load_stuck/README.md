# C906, C908, C910, X60 Non-Canonical Load Stuck

On T-Head XuanTie C906, C910, and C908 we find that a load from a non-canonical pointer that is backed by real virtual memory in the non-canonical part is just stuck.
A non-vulnerable CPU should raise an exception (segmentation fault).

## Building

Build the PoC with:
``` sh
make
```

### Running

Run the PoC with:
``` sh
./non_canonical_load_stuck
```

Expected output:
```
On a non-vulnerable CPU, this should segfault. On a vulnerable CPU, this program never terminates...

(No termination)
```
