import functools, warnings
from colorama import just_fix_windows_console, Fore, Back, Style
just_fix_windows_console()

from pysoltrace import soltrace_constants as _STC, glue
from pysoltrace.api.dll import STATIC_DLL as _STATIC_DLL

###################################
# exception and warning reporting #
###################################
class STAPIv2Exception(Exception):
    def __init__(self, code, name, msg) -> None:
        super().__init__(f'{Fore.RED}[stapi_v2] - Call returned with error code ({code}: {name}).{Style.RESET_ALL}\n  {msg}')
        self.code = code
        self.name = name
        self.message = msg

STAPI_V2_WARNING_PREFIX = '[stapi_v2] - Call returned with warning code'
STAPIv2Warning = lambda code, name, msg: warnings.warn(
    f'{Fore.YELLOW}{STAPI_V2_WARNING_PREFIX} ({code}: {name}).{Style.RESET_ALL}\n  {msg}',
    stacklevel=4
)

def _get_msg(code, msgs): return _STC.ST_RETURN_CODE_NAME[code], msgs[code]
    
def check_return_code(code):
    if _STATIC_DLL.st_is_success(code) == glue.st_return_code.ST_RC_SUCCESS: return
    elif _STATIC_DLL.st_is_error(code) == glue.st_return_code.ST_RC_SUCCESS:
        raise STAPIv2Exception(code, *_get_msg(code, _STC.ST_RETURN_CODE_ERROR_MSG))
    elif _STATIC_DLL.st_is_warning(code) == glue.st_return_code.ST_RC_SUCCESS:
        STAPIv2Warning(code, *_get_msg(code, _STC.ST_RETURN_CODE_WARNING_MSG))
    else:
        raise STAPIv2Exception(code, 'UNKNOWN', 'Unknown return code received.')

def st_function(func):
    @functools.wraps(func)
    def wrapper(*args, **kwargs):
        code_rt = func(*args, **kwargs)
        if isinstance(code_rt, tuple):
            check_return_code(code_rt[0])
            # if need to return a function to produce return args
            # assert len(rt) <= 1, f'Expected at most one return value, got {len(rt)}'
            # return rt[0]() if len(rt) == 1 else None

            return code_rt[1] if len(code_rt) == 2 else code_rt[1:] if len(code_rt) > 2 else None
        else: check_return_code(code_rt)
    return wrapper
