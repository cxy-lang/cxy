"""LLDB debug helpers and type summaries for Cxy binaries built with `cxy build -g`.

Usage inside LLDB:
    command script import /path/to/tools/cxy_lldb.py

Or auto-load in ~/.lldbinit:
    command script import /path/to/cxy-cxy/tools/cxy_lldb.py

Or launch directly:
    lldb -o "command script import tools/cxy_lldb.py" /tmp/hello

Provides:
  - Type summaries for Cxy `String`, `strview`, `Vector`, slices, `Optional`, `Result`, `Union`, and closures
  - `cxy-p <expr>`: evaluate and print an expression with its Cxy type name from `__cxy_typetab`
  - `cxy-vars`: print current frame variables with Cxy type names from `__cxy_typetab` (hiding compiler temps)
  - `cxy-bt`:   print backtrace with Cxy display names resolved from `__cxy_symtab`
"""

import re
import lldb

_C_TO_CXY_PRIMS = {
    "int8_t": "i8",
    "int16_t": "i16",
    "int32_t": "i32",
    "int64_t": "i64",
    "int128_t": "i128",
    "uint8_t": "u8",
    "uint16_t": "u16",
    "uint32_t": "u32",
    "uint64_t": "u64",
    "uint128_t": "u128",
    "float": "f32",
    "double": "f64",
    "char *": "string",
    "const char *": "string",
}

_SYNTH_VAR_RE = re.compile(r"^(__t[0-9]+|__drop_[0-9]+|__ret_tmp|__ret|v[0-9]+___.*|g___cxy_.*)$")


def _deref_if_ptr(valobj):
    if valobj.TypeIsPointerType():
        if valobj.GetValueAsUnsigned(0) == 0:
            return None
        return valobj.Dereference()
    return valobj


def _read_bytes(process, addr, length, limit=256):
    if addr == 0 or length == 0:
        return '""'
    n = min(length, limit)
    err = lldb.SBError()
    data = process.ReadMemory(addr, n, err)
    if err.Fail() or data is None:
        return "<unreadable>"
    text = data.decode("utf-8", errors="replace")
    escaped = (
        text.replace("\\", "\\\\")
        .replace('"', '\\"')
        .replace("\n", "\\n")
        .replace("\r", "\\r")
        .replace("\t", "\\t")
    )
    suffix = "..." if length > limit else ""
    return f'"{escaped}{suffix}"'


def _fmt_val(val):
    if val is None or not val.IsValid():
        return ""
    summary = val.GetSummary()
    if summary:
        return summary
    if val.TypeIsPointerType():
        addr = val.GetValueAsUnsigned(0)
        return "null" if addr == 0 else f"0x{addr:x}"
    v = val.GetValue()
    if v is not None:
        return v
    num = val.GetNumChildren()
    if num > 0:
        parts = []
        for i in range(min(num, 8)):
            ch = val.GetChildAtIndex(i)
            cname = ch.GetName() or f"_{i}"
            if cname == "__vptr":
                continue
            parts.append(f"{cname}: {_fmt_val(ch)}")
        if num > 8:
            parts.append("...")
        return "{ " + ", ".join(parts) + " }"
    return str(val)


def cxy_string_summary(valobj, _internal_dict):
    obj = _deref_if_ptr(valobj)
    if obj is None:
        return "null"
    data = obj.GetChildMemberWithName("_data")
    if not data.IsValid():
        data = obj.GetChildMemberWithName("s")
    if not data.IsValid():
        data = obj.GetChildMemberWithName("data")
    size = obj.GetChildMemberWithName("_size")
    if not size.IsValid():
        size = obj.GetChildMemberWithName("size")
    if not size.IsValid():
        size = obj.GetChildMemberWithName("len")
    if not data.IsValid() or not size.IsValid():
        return ""
    length = size.GetValueAsUnsigned(0)
    addr = data.GetValueAsUnsigned(0)
    return _read_bytes(valobj.GetProcess(), addr, length)


def cxy_vector_summary(valobj, _internal_dict):
    obj = _deref_if_ptr(valobj)
    if obj is None:
        return "null"
    size = obj.GetChildMemberWithName("_size")
    cap = obj.GetChildMemberWithName("_capacity")
    if not cap.IsValid():
        cap = obj.GetChildMemberWithName("_cap")
    data = obj.GetChildMemberWithName("_data")
    if not size.IsValid():
        return ""
    n = size.GetValueAsUnsigned(0)
    header = f"len={n}, cap={cap.GetValueAsUnsigned(0)}" if cap.IsValid() else f"len={n}"
    if n == 0 or not data.IsValid() or data.GetValueAsUnsigned(0) == 0:
        return f"({header}) []"
    preview = []
    limit = min(n, 8)
    elem_type = data.GetType().GetPointeeType()
    elem_size = elem_type.GetByteSize()
    base_addr = data.GetValueAsUnsigned(0)
    if elem_size > 0:
        for i in range(limit):
            el = data.CreateValueFromAddress(f"[{i}]", base_addr + i * elem_size, elem_type)
            preview.append(_fmt_val(el))
    if n > limit:
        preview.append("...")
    return f"({header}) [{', '.join(preview)}]"


def cxy_slice_summary(valobj, _internal_dict):
    obj = _deref_if_ptr(valobj)
    if obj is None:
        return "null"
    length = obj.GetChildMemberWithName("len")
    if length.IsValid():
        return f"slice[len={length.GetValueAsUnsigned(0)}]"
    return ""


def cxy_optional_summary(valobj, _internal_dict):
    obj = _deref_if_ptr(valobj)
    if obj is None:
        return "null"
    tag = obj.GetChildMemberWithName("tag")
    val = obj.GetChildMemberWithName("val")
    if not tag.IsValid():
        return ""
    if tag.GetValueAsUnsigned(0) == 0:
        return "null"
    if val.IsValid():
        return f"Some({_fmt_val(val)})"
    return "Some(...)"


def cxy_result_summary(valobj, _internal_dict):
    obj = _deref_if_ptr(valobj)
    if obj is None:
        return "null"
    tag = obj.GetChildMemberWithName("tag")
    val = obj.GetChildMemberWithName("val")
    if not tag.IsValid():
        return ""
    if tag.GetValueAsUnsigned(0) == 0:
        ok_val = val.GetChildMemberWithName("_0") if val.IsValid() else None
        if ok_val and ok_val.IsValid():
            return f"Ok({_fmt_val(ok_val)})"
        return "Ok()"
    err_val = val.GetChildMemberWithName("_1") if val.IsValid() else None
    err_ptr = err_val.GetValueAsUnsigned(0) if (err_val and err_val.IsValid()) else 0
    return f"Err(0x{err_ptr:x})"


def cxy_union_summary(valobj, _internal_dict):
    obj = _deref_if_ptr(valobj)
    if obj is None:
        return "null"
    tag = obj.GetChildMemberWithName("tag")
    val = obj.GetChildMemberWithName("val")
    if not tag.IsValid() or not val.IsValid():
        return ""
    idx = tag.GetValueAsUnsigned(0)
    active = val.GetChildMemberWithName(f"_{idx}")
    if active and active.IsValid():
        return f"[{idx}] {_fmt_val(active)}"
    return f"tag={idx}"


def cxy_closure_summary(valobj, _internal_dict):
    obj = _deref_if_ptr(valobj)
    if obj is None:
        return "null"
    fn_val = obj.GetChildMemberWithName("fn")
    if not fn_val.IsValid():
        return ""
    fn_addr = fn_val.GetValueAsUnsigned(0)
    if fn_addr == 0:
        return "null"
    env_val = obj.GetChildMemberWithName("env")
    env_addr = env_val.GetValueAsUnsigned(0) if env_val.IsValid() else 0
    if env_addr == 0:
        return f"<closure fn=0x{fn_addr:x}>"
    return f"<closure fn=0x{fn_addr:x}, env=0x{env_addr:x}>"


def _load_symtab(target):
    by_cname = {}
    symtab = target.FindFirstGlobalVariable("__cxy_symtab")
    count_var = target.FindFirstGlobalVariable("__cxy_symtab_count")
    if not symtab.IsValid() or not count_var.IsValid():
        return by_cname
    count = count_var.GetValueAsUnsigned(0)
    for i in range(count):
        entry = symtab.GetChildAtIndex(i, lldb.eNoDynamicValues, True)
        if not entry.IsValid():
            break
        cname_val = entry.GetChildMemberWithName("cName")
        name_val = entry.GetChildMemberWithName("name")
        file_val = entry.GetChildMemberWithName("file")
        line_val = entry.GetChildMemberWithName("line")
        if cname_val.IsValid() and name_val.IsValid():
            cname = (cname_val.GetSummary() or "").strip('"')
            name = (name_val.GetSummary() or "").strip('"')
            fpath = (file_val.GetSummary() or "").strip('"') if file_val.IsValid() else ""
            line = line_val.GetValueAsUnsigned(0) if line_val.IsValid() else 0
            if cname:
                by_cname[cname] = (name, fpath, line)
    return by_cname


def _load_typetab(target):
    by_cname = {}
    typetab = target.FindFirstGlobalVariable("__cxy_typetab")
    count_var = target.FindFirstGlobalVariable("__cxy_typetab_count")
    if not typetab.IsValid() or not count_var.IsValid():
        return by_cname
    count = count_var.GetValueAsUnsigned(0)
    for i in range(count):
        entry = typetab.GetChildAtIndex(i, lldb.eNoDynamicValues, True)
        if not entry.IsValid():
            break
        cname_val = entry.GetChildMemberWithName("cName")
        name_val = entry.GetChildMemberWithName("name")
        cls_val = entry.GetChildMemberWithName("isClass")
        if cname_val.IsValid() and name_val.IsValid():
            cname = (cname_val.GetSummary() or "").strip('"')
            name = (name_val.GetSummary() or "").strip('"')
            is_cls = bool(cls_val.GetValueAsUnsigned(0)) if cls_val.IsValid() else False
            if cname:
                by_cname[cname] = (name, is_cls)
    return by_cname


def _normalize_cxy_display(name):
    # Compact union pipes (`string | i32` -> `string|i32`) and literal args (`Int(32)` -> `32`)
    name = name.replace(" | ", "|")
    name = re.sub(r"\b(?:Int|UInt|Float|Bool|Char)\(([^)]+)\)", r"\1", name)
    return name


def _format_cxy_type(raw_type, typetab):
    t = raw_type.strip()
    if t in _C_TO_CXY_PRIMS:
        return _C_TO_CXY_PRIMS[t]
    is_const = False
    if t.startswith("const "):
        is_const = True
        t = t[6:].strip()
    if t.startswith("struct "):
        t = t[7:].strip()
    elif t.startswith("union "):
        t = t[6:].strip()
    stars = 0
    while t.endswith("*"):
        stars += 1
        t = t[:-1].strip()
    base = t
    if base in typetab:
        cxy_name, is_cls = typetab[base]
        cxy_name = _normalize_cxy_display(cxy_name)
        if is_cls and stars > 0:
            stars -= 1
        prefix = "^" * stars
        if is_const and prefix:
            return f"{prefix}const {cxy_name}"
        return f"{prefix}{cxy_name}"
    if base in _C_TO_CXY_PRIMS and stars == 0:
        return _C_TO_CXY_PRIMS[base]
    return _normalize_cxy_display(raw_type)


def cxy_p_cmd(debugger, command, result, _internal_dict):
    expr = command.strip()
    if not expr:
        result.PutCString("Usage: cxy-p <expr>")
        return
    target = debugger.GetSelectedTarget()
    process = target.GetProcess()
    thread = process.GetSelectedThread()
    frame = thread.GetSelectedFrame()
    if not frame.IsValid():
        result.PutCString("No active stack frame.")
        return
    val = frame.FindVariable(expr)
    if not val.IsValid():
        val = frame.EvaluateExpression(expr)
    if not val.IsValid() or val.GetError().Fail():
        result.PutCString(f"error: {val.GetError().GetCString() or 'cannot evaluate expression'}")
        return
    typetab = _load_typetab(target)
    cxy_ty = _format_cxy_type(val.GetTypeName() or "", typetab)
    result.PutCString(f"({cxy_ty}) {_fmt_val(val)}")


def cxy_vars_cmd(debugger, _command, result, _internal_dict):
    target = debugger.GetSelectedTarget()
    process = target.GetProcess()
    thread = process.GetSelectedThread()
    frame = thread.GetSelectedFrame()
    if not frame.IsValid():
        result.PutCString("No active stack frame.")
        return
    typetab = _load_typetab(target)
    fn_name = frame.GetFunctionName() or ""
    for var in frame.GetVariables(True, True, False, True):
        name = var.GetName() or ""
        if _SYNTH_VAR_RE.match(name):
            continue
        if fn_name == "main" and name in ("argc", "argv"):
            continue
        cxy_ty = _format_cxy_type(var.GetTypeName() or "", typetab)
        result.PutCString(f"  {name}: {cxy_ty} = {_fmt_val(var)}")


def cxy_bt_cmd(debugger, _command, result, _internal_dict):
    target = debugger.GetSelectedTarget()
    process = target.GetProcess()
    thread = process.GetSelectedThread()
    if not thread.IsValid():
        result.PutCString("No active thread.")
        return
    syms = _load_symtab(target)
    for idx in range(thread.GetNumFrames()):
        frame = thread.GetFrameAtIndex(idx)
        fn = frame.GetFunctionName() or "<unknown>"
        line_entry = frame.GetLineEntry()
        loc = ""
        if line_entry.IsValid() and line_entry.GetFileSpec().IsValid():
            loc = f" at {line_entry.GetFileSpec().GetFilename()}:{line_entry.GetLine()}"
        if fn in syms:
            cxy_name, fpath, fline = syms[fn]
            if not loc and fpath:
                loc = f" at {fpath}:{fline}"
            result.PutCString(f"  #{idx}: {cxy_name} [{fn}]{loc}")
        else:
            result.PutCString(f"  #{idx}: {fn}{loc}")


def __lldb_init_module(debugger, _internal_dict):
    # Use `[*]` instead of `\*` so LLDB's double-quoted command parser never strips the escape.
    cmds = [
        'type summary add -C true -x "^(const )?(String|strview)$" -F cxy_lldb.cxy_string_summary -w cxy',
        'type summary add -C true -x "^(const )?(struct )?cxy_(String|__string)_[0-9]+( [*])?$" -F cxy_lldb.cxy_string_summary -w cxy',
        'type summary add -C true -x "^(const )?(struct )?cxy_strview_[0-9]+( [*])?$" -F cxy_lldb.cxy_string_summary -w cxy',
        'type summary add -C true -x "^(const )?(struct )?cxy_Vector_.*_[0-9]+( [*])?$" -F cxy_lldb.cxy_vector_summary -w cxy',
        'type summary add -C true -x "^(const )?(struct )?__cxy_sl_.*( [*])?$" -F cxy_lldb.cxy_slice_summary -w cxy',
        'type summary add -C true -x "^(const )?(struct )?__cxy_opt_.*( [*])?$" -F cxy_lldb.cxy_optional_summary -w cxy',
        'type summary add -C true -x "^(const )?(struct )?__cxy_res_.*( [*])?$" -F cxy_lldb.cxy_result_summary -w cxy',
        'type summary add -C true -x "^(const )?(struct )?__cxy_un_.*( [*])?$" -F cxy_lldb.cxy_union_summary -w cxy',
        'type summary add -C true -x "^(const )?(struct )?__cxy_cl_.*( [*])?$" -F cxy_lldb.cxy_closure_summary -w cxy',
        "type category enable cxy",
        "command script add -f cxy_lldb.cxy_p_cmd cxy-p",
        "command script add -f cxy_lldb.cxy_vars_cmd cxy-vars",
        "command script add -f cxy_lldb.cxy_bt_cmd cxy-bt",
        "command unalias p",
        "command alias p cxy-p",
        "command alias cp dwim-print --",
    ]
    for c in cmds:
        debugger.HandleCommand(c)
    print("Loaded Cxy LLDB formatters and commands (p/cxy-p, cp, cxy-vars, cxy-bt).")
