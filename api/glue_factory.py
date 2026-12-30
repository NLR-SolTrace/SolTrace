#!/usr/bin/env python3

from __future__ import annotations

import argparse, re, sys
from dataclasses import dataclass, field
from pathlib import Path
from functools import reduce

parser = argparse.ArgumentParser(description="Build glue code for SolTrace API.")

parser.add_argument('-nv', action='store_true')

is_nv_glue = parser.parse_args().nv

current_dir = Path().absolute()
stapi_v2_h  = current_dir / 'stapi_v2.h'
stapi_abi_h = current_dir / 'stapi_abi.h'
py_module   = 'nvsoltrace' if is_nv_glue else 'pysoltrace'
py_dir      = current_dir / py_module / py_module
glue_py     = py_dir / 'glue.py'

_TAB = ' ' * 4

#########################################################
# defing regexes for parsing the stapi_v2.h header file #
# that is, these regexes define what gets glued between #
# stapi_v2.h and glue.py                                #
#########################################################

# for c comments, both /* */ and //, including multi-line comments
_COMMENT_RE = re.compile(r"/\*.*?\*/|//[^\n]*", re.DOTALL)

# for st_* functions
_STAPI_V2_FUNC_RE = re.compile(r'STAPI_V2\s*(?:inline\s+)?\s*st_return_t (?P<func>[A-Za-z_]\w*)\((?P<args>[\w\s,*=_0-9\[\]]*)\) (?:noexcept|STAPI_NOEXCEPT)\s*')

# for #define's with version info
_VERSION_DEFINE_RE = re.compile(r'#define\s+(?P<name>ST_A(?:B|P)I_VERSION(?:[\w])*)\s+(?P<def>[0-9])')

# for typedefs, but not enums
_TYPEDEF_RE = re.compile(r"typedef\s+(?!(enum)\b)(?P<type>[\w_*]+?) (?P<name>[^;{}()\[\]]+?)\s*;")

# for function pointers, but not function declarations
_FUNCPTR_RE = re.compile(
    r"typedef\s+(?P<ret>[A-Za-z_][\w\s]*?\**)\s*\(\s*\*\s*(?P<name>[A-Za-z_]\w*)\s*\)"
    r"\s*\(\s*(?P<args>[^)]*)\)\s*;",
)

# for enums, but not plain typedefs (aliasing)
_ENUM_RE = re.compile(
    r"(?:typedef\s+)?enum\s*(?:class\s+)?\s*(?:(?P<tag>[A-Za-z_]\w*)\s*)?"
    r"(?:STAPI_ENUM_BASE\(\s*(?P<underlying>[A-Za-z_][\w\s]*?)\s*\)\s*)?"
    r"\{(?P<body>[^}]*)\}\s*(?:(?P<name>[A-Za-z_]\w*)\s*)?;",
    re.DOTALL,
)

# for struct and union headers, but not their bodies
# see definition and use of _find_matching_brace(), _NAME_SEMI_RE, 
# and clean_struct_body() for how the rest of the body is handled 
_STRUCT_HEADER_RE = re.compile(
    r"typedef\s+(?P<kind>struct|union)\s*(?:(?P<tag>[A-Za-z_]\w*)\s*)?\{"
)

# for array definitions
_ARRAY_LENGTH_RE = re.compile(r"^(?P<name>[A-Za-z_]+)\s*\[\s*(?P<length>[0-9]+)\s*\]$")
# for struct and union names, but not their bodies
_NAME_SEMI_RE = re.compile(r"\s*(?P<name>[A-Za-z_]\w*)\s*;")

#########################################
# mapping c types to ctypes equivalents #
#########################################

_BASE_CTYPES: dict[str, str] = {
    "void":               'None',
    "void*":              'ctypes.c_void_p',
    "void *":             'ctypes.c_void_p',
    "char":               'ctypes.c_char',
    "char*":              'ctypes.c_char_p',
    "char *":             'ctypes.c_char_p',
    "signed char":        'ctypes.c_byte',
    "unsigned char":      'ctypes.c_ubyte',
    "short":              'ctypes.c_short',
    "short int":          'ctypes.c_short',
    "unsigned short":     'ctypes.c_ushort',
    "unsigned short int": 'ctypes.c_ushort',
    "int":                'ctypes.c_int',
    "unsigned int":       'ctypes.c_uint',
    "unsigned":           'ctypes.c_uint',
    "long":               'ctypes.c_long',
    "unsigned long":      'ctypes.c_ulong',
    "long long":          'ctypes.c_longlong',
    "unsigned long long": 'ctypes.c_ulonglong',
    "float":              'ctypes.c_float',
    "double":             'ctypes.c_double',
    "long double":        'ctypes.c_longdouble',
    "bool":               'ctypes.c_bool',
    "_Bool":              'ctypes.c_bool',
    "size_t":             'ctypes.c_size_t',
    "ssize_t":            'ctypes.c_ssize_t',
    "int8_t":             'ctypes.c_int8',
    "uint8_t":            'ctypes.c_uint8',
    "int16_t":            'ctypes.c_int16',
    "uint16_t":           'ctypes.c_uint16',
    "int32_t":            'ctypes.c_int32',
    "uint32_t":           'ctypes.c_uint32',
    "int64_t":            'ctypes.c_int64',
    "uint64_t":           'ctypes.c_uint64',
    "int_fast8_t":        'ctypes.c_int8',
    "uint_fast8_t":       'ctypes.c_uint8',
    "int_fast16_t":       'ctypes.c_int64',
    "uint_fast16_t":      'ctypes.c_uint64',
    "int_fast32_t":       'ctypes.c_int64',
    "uint_fast32_t":      'ctypes.c_uint64',
    "int_fast64_t":       'ctypes.c_int64',
    "uint_fast64_t":      'ctypes.c_uint64',
    "int_least8_t":       'ctypes.c_int8',
    "uint_least8_t":      'ctypes.c_uint8',
    "int_least16_t":      'ctypes.c_int16',
    "uint_least16_t":     'ctypes.c_uint16',
    "int_least32_t":      'ctypes.c_int32',
    "uint_least32_t":     'ctypes.c_uint32',
    "int_least64_t":      'ctypes.c_int64',
    "uint_least64_t":     'ctypes.c_uint64',
    "intmax_t":           'ctypes.c_int64',
    "uintmax_t":          'ctypes.c_uint64',
    "intptr_t":           'ctypes.c_ssize_t',
    "uintptr_t":          'ctypes.c_size_t',
    "ptrdiff_t":          'ctypes.c_ssize_t',
    "wchar_t":            'ctypes.c_wchar',
}

def _find_matching_brace(text: str, open_idx: int) -> int | None:
    """Given the index of an opening '{' in text, return the index of its
    matching closing '}' by simple depth counting. Returns None if
    unterminated. (Doesn't account for braces inside string/char literals
    -- essentially never seen inside a struct/union body in practice.)"""
    depth = 0
    for i in range(open_idx, len(text)):
        c = text[i]
        if c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                return i
    return None

####################################################################
# large strings for defining large chunks of stapi_v2.h or glue.py #
####################################################################

GLUE_PY_HEADER = """# ***THIS FILE IS GENERATED ON BUILD FOR THE API DO NOT MODIFY IT DIRECTLY***
# To modify, see the generation script glue_factory.py.

import ctypes, os, pathlib, sys
from enum import IntEnum

class has_defaults(ctypes.Structure):
    def __init__(self, *args, **kwargs):
        if len(self._field_defaults_):
            covered = set([f[0] for f in self._fields_[: len(args)]]) | set(kwargs.keys())
            for (fname, value) in self._field_defaults_:
                if fname not in covered: kwargs[fname] = value
        ctypes.Structure.__init__(self, *args, **kwargs)

class value_mixin:
    @property
    def value(self):
        return { field[0]: _f.value 
                           if hasattr(_f := getattr(self, field[0]), 'value') else 
                           _f 
                 for field in self._fields_ }

#################################################################
# the following definitions and classes are based on stapi_v2.h #
#################################################################

"""

DLL_FUNCTIONS_SETUP = """###################################################################################################
# the following two functions are used to setup the ctypes function pointers for the SolTrace API #
###################################################################################################

def get_dll(path: str = '') -> ctypes.CDLL:
    if not os.path.exists(path):
        raise FileNotFoundError(f'Could not find DLL at {path}')

    if sys.platform == "win32":
        if isinstance(path, pathlib.Path):
            path = str(path.resolve())
        os.add_dll_directory(path.rsplit(os.sep, maxsplit=1)[0])
        return ctypes.WinDLL(path)
    else: return ctypes.CDLL(path)

def setup_dll(path: str = '') -> ctypes.CDLL:
    pdll = get_dll(path)

"""

GLUE_PY_FOOTER = """    return pdll

"""

######################################################
# dataclasses for making ctypes mirrors of c structs #
######################################################

@dataclass
class type_def:
    name:     str          # name of this type
    c_def:    str          # what type this is defined as in header
    py_def:   str  = ''    # info required for making python mirror
    resolved: bool = False # is there all the information needed to generate glue
    start:    int  = -1    # where did this start in the header
    default:  str  = ''    # does this thing have a default value

@dataclass
class funcptr_def:
    name:     str                   # name of this function pointer
    c_def:    list[tuple[str, str]] # what type this is defined as in header
    py_def:   str  = ''             # info required for making python mirror
    resolved: bool = False          # is there all the information needed to generate glue
    start:    int  = -1             # where did this start in the header

@dataclass
class enum_def:
    name:     str                           # name of this type
    c_def:    str                           # how this is defined as in header
    py_type:  str                           # info required for making python mirror
    members:  list[tuple[str, int]] = \
        field(default_factory = lambda: []) # info required for making python mirror
    resolved: bool                  = False # is there all the information needed to generate glue
    start:    int                   = -1    # where did this start in the header
    
@dataclass
class struct_def:
    name:     str                           # name of this struct
    c_def:    list[tuple[str, str]]         # how this is defined as in header
    py_def:   list[type_def] = \
        field(default_factory = lambda: []) # members of this struct, info required for making python mirror
    resolved: bool           = False        # is there all the information needed to generate glue
    start:    int            = -1           # where did this start in the header

@dataclass
class func_def:
    name:     str                           # name of this function
    c_def:    list[tuple[str, str]]         # how this is defined as in header
    py_def:   list[type_def] = \
        field(default_factory = lambda: []) # arguments of this function, info required for making python mirror
    resolved: bool           = False        # is there all the information needed to generate glue
    start:    int            = -1           # where did this start in the header

    @property
    def enum_name(self): return 'CALL_' + self.name.upper()
    
    @property
    def struct_name(self): return 'args_' + self.name
    
    @property
    def union_name(self): return f'{self.name[3:]}_args'

def wrap_in_POINTERs(_type, count):
    for _ in range(count): _type = f'ctypes.POINTER({_type})'
    return _type

@dataclass
class context:
    defines:  dict[str, type_def] = field(default_factory = lambda: {})
    typedefs: dict[str, type_def] = field(default_factory = lambda: {})
    funcptrs: dict[str, funcptr_def] = field(default_factory = lambda: {})
    enums:    dict[str, enum_def] = field(default_factory = lambda: {})
    structs:  dict[str, struct_def] = field(default_factory = lambda: {})
    funcs:    dict[str, func_def] = field(default_factory = lambda: {})
    extras:   dict[str, str] = field(default_factory = lambda: {})

    def _resolve_type(self, _type: str) -> bool:
        if   _type in _BASE_CTYPES:  return _BASE_CTYPES[_type]
        elif _type in self.typedefs: return self.typedefs[_type]
        elif _type in self.funcptrs: return self.funcptrs[_type]
        elif _type in self.enums:    return self.enums[_type]
        elif _type in self.structs:  return self.structs[_type]
        elif _type in self.extras:   return self.extras[_type]
        return False

    def _resolve_ptr_type(self, _type: str, ptr_count: int):
        # if already found pointer, then don't do any thing else
        if   _type in _BASE_CTYPES: return _BASE_CTYPES[_type]
        elif _type in self.extras:  return self.extras[_type]

        base_type = _type.split()[0]

        if base_type in _BASE_CTYPES:
            wrapped = wrap_in_POINTERs(_BASE_CTYPES[base_type], ptr_count)
            _BASE_CTYPES[_type] = wrapped
            return wrapped
        elif base_type in self.typedefs:
            wrapped = wrap_in_POINTERs(self.typedefs[base_type].name, ptr_count)
            self.extras[_type] = wrapped
            return wrapped
        elif base_type in self.structs:
            wrapped = wrap_in_POINTERs(self.structs[base_type].name, ptr_count)
            self.extras[_type] = wrapped
            return wrapped
        elif base_type in self.extras:
            wrapped = wrap_in_POINTERs(self.extras[base_type].name, ptr_count)
            self.extras[_type] = wrapped
            return wrapped
        return False

    # printers for debugging
    def print_typedefs(self):
        for k in self.typedefs:
            print(self.typedefs[k])
            print(glue_typedef(self.typedefs[k]))
    
    def print_funcptrs(self):
        for k in self.funcptrs:
            print(self.funcptrs[k])
    
    def print_enums(self):
        for k in self.enums:
            print(self.enums[k])
            print(glue_enum(self.enums[k]))
    
    def print_structs(self):
        for k in self.structs:
            print(self.structs[k])
            print(glue_struct(self.structs[k]))
    
    def print_funcs(self):
        for k in self.funcs:
            print(self.funcs[k])
            print(glue_func(self.funcs[k]))
    
    def print_extras(self):
        for k in self.extras:
            print(self.extras[k])
            
#####################################
# clean strings to something useful #
#####################################

def clean_file(path: Path):
    raw = path.read_bytes().decode("utf-8", errors="replace")
    # remove comments file
    return _COMMENT_RE.sub(" ", raw)

def clean_funcptr_body(funcptr_body: str) -> list[tuple[str, str]]:
    # drop qualifiers
    unqualified = re.sub(r"\b(const|volatile)\b", "", funcptr_body)
    # pad pointer declarations
    padded = re.sub(r"\*", " * ", unqualified)
    return [tuple(arg.strip().rsplit(maxsplit = 1)) for arg in re.split(r'\s*,\s*', padded) if len(arg.strip()) > 0]

def clean_enum_body(enum_body: str) -> list[tuple[str, str]]:
    members = enum_body.split(',')
    enum = 0
    rt = []
    for m in members:
        # check if enum reset
        if m.count('='):
            m, enum = re.split(r'\s*=\s*', m)
            enum = int(enum)
        # append member name and enum value
        rt.append((m.strip(), enum))
        enum += 1
    return rt

def clean_struct_body(struct_body: str) -> list[tuple[str, str]]:
    # drop qualifiers
    unqualified = re.sub(r"\b(const|volatile)\b", "", struct_body)
    # collapse defaults
    collapsed = re.sub(r"\s*=\s*", "=", unqualified)
    # pad pointer declarations
    padded = re.sub(r"\*", " * ", collapsed)
    cleaned = re.sub(r"\s+", " ", padded)
    return [tuple(type_name.strip().rsplit(maxsplit = 1)) for type_name in cleaned.split(';')[:-1]]

def clean_stapi_v2_args(args_match: str):
    if len(args_match) == 0: return []

    # drop qualifiers
    unqualified = re.sub(r"\b(const|volatile)\b", "", args_match)
    # collapse defaults
    collapsed = re.sub(r"\s*=\s*", "=", unqualified)
    # pad pointer declarations
    padded = re.sub(r"\*", " * ", collapsed)
    cleaned = re.sub(r"\s+", " ", padded).split(',')
    return [tuple(type_name.strip().rsplit(maxsplit = 1)) for type_name in cleaned]

#########################################################
# decide what to do with each kind of thing being glued #
#########################################################

def track_define(_name: str, _def: str, start: int, _cxt: context):
    _cxt.defines[_name] = type_def(_name, _def, _def, True, start)

def track_typedef(_type: str, _name: str, start: int, _cxt: context):
    existing = _cxt._resolve_type(_type)
    if existing:
        if isinstance(existing, str): 
            _cxt.typedefs[_name] = type_def(_name, _type, existing, True, start)
        elif isinstance(existing, type_def):
            _cxt.typedefs[_name] = type_def(_name, _type, existing.py_def, True, start)
        else: raise NotImplementedError
    else: _cxt.typedefs[_name] = type_def(_name, _type, '', False, start)

def track_listed_member(_type: str, _name: str, _cxt: context):
    """track something that was listed in the definition of a struct or function, and return a type_def for it"""

    default = ''
    if _name.count('='):
        _name, default = re.split(r'\s*=\s*', _name)

    array = ''
    if (match := _ARRAY_LENGTH_RE.match(_name)):
        _name = match.group('name')
        array = f" * {match.group('length')}"
    
    ptr_count = _type.count('*')

    if ptr_count != 0:
        _cxt_type = _cxt._resolve_ptr_type(_type, ptr_count)
    else:
        _cxt_type =_cxt._resolve_type(_type)

    py_def = ''
    resolved = True
    if isinstance(_cxt_type, str):
        py_def = _cxt_type
    elif isinstance(_cxt_type, (type_def, funcptr_def)):
        py_def = _cxt_type.py_def
    elif isinstance(_cxt_type, enum_def):
        py_def = _cxt_type.py_type
    elif _cxt_type == False:
        resolved = False
    else: raise NotImplementedError

    return type_def(_name, _type, py_def + array, resolved, -1, default)

def track_funcptr(_func_name: str, _args: list[tuple[str, str]], ret: str, start: int, _cxt: context):
    args_def = [track_listed_member(_type, _name, _cxt) for _type, _name in _args]
    ret_def = track_listed_member(ret, 'return', _cxt)
    _num_unresolved = reduce(lambda accum, n: accum + int(not n.resolved), args_def, 0)

    py_def = ''
    if not bool(_num_unresolved) and ret_def.resolved:
        py_def = 'ctypes.CFUNCTYPE(' \
                 + ret_def.py_def + ', ' \
                 + ', '.join([a.py_def for a in args_def]) + ')'
    
    _cxt.funcptrs[_func_name] = funcptr_def(_func_name,
                                            _args,
                                            py_def,
                                            not bool(_num_unresolved) and ret_def.resolved,
                                            start)

def track_enum(_type: str,
               _name: str,
               start: int,
               members: list[tuple[str, int]],
               _cxt: context):
    existing = _cxt._resolve_type(_type)
    if existing:
        if isinstance(existing, str): 
            _cxt.enums[_name] = enum_def(_name, _type, existing, members, True, start)
        elif isinstance(existing, type_def):
            _cxt.enums[_name] = enum_def(_name, _type, existing.py_def, members, True, start)
        else: raise NotImplementedError
    else: _cxt.enums[_name] = enum_def(_name, _type, 'ctypes.c_uint32', members, True, start)

def track_struct(name: str, body: list[tuple[str, str]], start: int, _cxt: context):
    members = []

    for _type, _name in body:
        # multiple definitions
        if ',' in _type:
            # get type and other definitions
            _type, *others = _type.split(' ')
            # drop trailing comma in others list 
            _names = [*[o[:-1] for o in others], _name]
            for _n in _names:
                members.append(track_listed_member(_type, _n, _cxt))
        else:
            members.append(track_listed_member(_type, _name, _cxt))

    _num_unresolved = reduce(lambda accum, n: accum + int(not n.resolved), members, 0)
    _cxt.structs[name] = struct_def(name, body, members, not bool(_num_unresolved), start)

def track_func(func_name: str,
               _args: list[tuple[str, str]],
               start: int,
               _cxt: context):
    py_def = [track_listed_member(_type, _name, _cxt) for _type, _name in _args]
    _num_unresolved = reduce(lambda accum, n: accum + int(not n.resolved), py_def, 0)
    _cxt.funcs[func_name] = func_def(func_name,
                                     _args,
                                     py_def,
                                     not bool(_num_unresolved),
                                     start)

def track_file_str(file: str, offset: int, _cxt: context):
    for match in _VERSION_DEFINE_RE.finditer(file):
        track_define(match.group('name'),
                     match.group('def'),
                     match.start() + offset,
                     _cxt)

    for match in _TYPEDEF_RE.finditer(file):
        track_typedef(match.group('type'),
                      match.group('name'),
                      match.start() + offset,
                      _cxt)

    for match in _FUNCPTR_RE.finditer(file):
        clean_args = clean_funcptr_body(match.group('args'))
        track_funcptr(match.group('name'),
                      clean_args,
                      match.group('ret'),
                      match.start() + offset,
                      _cxt)

    
    for match in _ENUM_RE.finditer(file):
        track_enum(match.group('underlying'),
                   match.group('tag'),
                   match.start() + offset,
                   clean_enum_body(match.group('body')),
                   _cxt)
    
    for match in _STRUCT_HEADER_RE.finditer(file):
        ender = _find_matching_brace(file, match.end() - 1)
        name_match = _NAME_SEMI_RE.match(file, ender + 1)
        struct_body = clean_struct_body(file[match.end():ender])
        track_struct(name_match.group('name'),
                     struct_body,
                     match.start() + offset,
                     _cxt)

    for match in _STAPI_V2_FUNC_RE.finditer(file):
        clean_args = clean_stapi_v2_args(match.group('args'))
        track_func(match.group('func'),
                   clean_args,
                   match.start() + offset,
                   _cxt)

################################
# what does the glue look like #
################################

def glue_typedef(td: type_def) -> str:
    return f'{td.name} = {td.py_def}\n\n'

def glue_enum(e: enum_def) -> str:
    rt = f'class {e.name}(IntEnum):\n'
    longest = max(*[len(m[0]) for m in e.members])
    for m in e.members:
        rt += f'{_TAB}{m[0]:<{longest}} = {m[1]}\n'
    return rt + '\n'

def glue_class_list_of_tuples(name: str, members: list[type_def], default_toggle: bool = False):
    rt = f'{_TAB}{name} = [\n'
    longest = max(*[len(m.name) + 4 for m in members]) if len(members) > 1 else 0
    for m in members:
        _f = f'("{m.name}",'
        rt += f'{_TAB * 2}{_f:<{longest}} {m.default if default_toggle else m.py_def}),\n'
    rt += f'{_TAB}]\n'
    return rt

def glue_struct(s: struct_def) -> str:
    has_defaults = reduce(lambda accum, n: accum or len(n.default) > 0, s.py_def, False)
    defaults = ''
    if has_defaults:
        default_members = [m for m in s.py_def if len(m.default)]
        defaults = '\n' + glue_class_list_of_tuples('_field_defaults_', default_members, True)
    _name = s.struct_name if isinstance(s, func_def) else s.name
    _fields = s.py_def[1:] if isinstance(s, func_def) else s.py_def

    if len(_fields) == 0:
        return f'class {_name}(empty_args): pass \n\n'
    
    rt = f'class {_name}({"has_defaults" if has_defaults else "ctypes.Structure"}, value_mixin):\n'
    rt += glue_class_list_of_tuples('_fields_', s.py_def[1:] if isinstance(s, func_def) else s.py_def)
    rt += defaults

    return rt + '\n'

def glue_func(f: func_def) -> str:
    rt = f'{_TAB}pdll.{f.name}.restype  = st_return_t\n'
    _argstypes = f'{_TAB}pdll.{f.name}.argtypes = ['
    buf_len = len(_argstypes)
    rt += _argstypes
    rt += f',\n{buf_len * " "}'.join([a.py_def for a in f.py_def]) + ']\n\n'
    return rt

###########################
# start of script process #
###########################

if __name__ == '__main__':
    if not stapi_v2_h.exists(): sys.exit(1)

    files = [*map(clean_file, [stapi_abi_h, stapi_v2_h])]
    
    cxt = context()

    for i, f in enumerate(files):
        offset = len(files[i - 1]) if i > 0 else 0
        track_file_str(f, offset, cxt)

    _to_list = lambda _dict: [v for v in _dict.values()]
    _defined_things = sorted([*_to_list(cxt.defines),
                              *_to_list(cxt.typedefs),
                              *_to_list(cxt.enums),
                              *_to_list(cxt.structs)],
                             key = lambda item: item.start)
    _sorted_funcs = sorted([*_to_list(cxt.funcs)], key = lambda item: item.start)

    for _f in _sorted_funcs:
        if not _f.resolved:
            print(_f)
    
    ###################
    # writing glue.py #
    ###################

    with open(glue_py, mode='w', encoding='utf-8', newline='\n') as glue_f:
        glue_f.write(GLUE_PY_HEADER)

        # glue stuff from stapi_v2.h
        for _ in _defined_things:
            if _.resolved:
                if isinstance(_, type_def):
                    glue_f.write(glue_typedef(_))
                elif isinstance(_, enum_def):
                    glue_f.write(glue_enum(_))
                elif isinstance(_, struct_def):
                    glue_f.write(glue_struct(_))

        # glue function for dll setting up
        glue_f.write(DLL_FUNCTIONS_SETUP)

        for _ in _sorted_funcs:
            if _.resolved:
                glue_f.write(glue_func(_))

        glue_f.write(GLUE_PY_FOOTER)

    print(f' [glue_factory.py] - Wrote {glue_py}')

    sys.exit(0)
