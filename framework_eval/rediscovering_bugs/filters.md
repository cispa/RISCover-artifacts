# V1
```Python
def filter_v1(inp):
    triggers = [
      #"fcvt.w.s"
      #"fcvt.wu.s"
      "fmin.s"
      "fmax.s"
      "fsqrt.s"
      "fmul.s"
      "fmul.d"
      "fadd.s"
      "fsub.s"
      "fdiv.s"
      "fdiv.d"
      "flt.s"
      "fle.s"
      "feq.s"
      #"fcvt.l.s"
      #"fcvt.lu.s"
      #"fcvt.s.w"
      #"fcvt.s.wu"
      #"fcvt.s.l"
      #"fcvt.s.lu"
      #"fcvt.d.s"
      "fmin.d"
      "fmax.d"
    ]
    for instr in inp.instr_seq:
        d = rvop.disassemble(instr)
        if d in triggers:
            print("Filtering v1")
            return True
    return False
```

# V2
```Python
def filter_v2(inp):
    triggers = [
      #"fcvt.w.s"
      #"fcvt.wu.s"
      #"fmin.s"
      "fmax.s"
      "fsqrt.s"
      "fmul.s"
      "fmul.d"
      "fadd.s"
      "fsub.s"
      "fdiv.s"
      "fdiv.d"
      "flt.s"
      "fle.s"
      "feq.s"
      #"fcvt.l.s"
      #"fcvt.lu.s"
      "fcvt.s.w"
      "fcvt.s.wu"
      "fcvt.s.l"
      "fcvt.s.lu"
      #"fcvt.d.s"
      #"fmin.d"
      "fmax.d"
    ]
    for instr in inp.instr_seq:
        d = rvop.disassemble(instr)
        if d in triggers:
            print("Filtering v2")
            return True
    return False
```