from __future__ import annotations

import ctypes, os, sys, weakref

from pysoltrace.api.utils import check_return_code


class SessionClosedError(RuntimeError):
    """The context has already been freed."""

def _release(dll, pcxt: ctypes.c_void_p, quiet: bool):
    """
    Free the native context once. 
    weakref.finalize keeps its arguments alive, so this must not receive
    the handle class itself (that would make the handle immortal).
    """
    
    ptr = pcxt.value
    # if already freed, return
    if not ptr: return None
    
    # mark closed before the native call, so a failure can't be retried
    # into a double free
    pcxt.value = None
    
    code = dll.st_free_context(ptr)
    
    if not quiet:
        try:
            sys.stdout.write(f'Freed context ({ptr:#x}) with code ({code}) from SolTrace DLL ({dll})\n')
        except Exception:
            # stdout may be gone at interpreter exit
            pass
    
    return code

####################################################################
# class wrapping st_context_v2_t pointer and controlling lifecycle # 
####################################################################

class SessionContext:
    """Controls a user's api session using st_context_v2_t"""
    __slots__ = ('_dll', '_c_pcxt', '_ptx_location', '_finalizer', '__weakref__')

    def __init__(self, dll, pcxt: ctypes.c_void_p, ptx_location: bytes, quiet: bool):
        self._dll = dll
        # shared ctypes pointer to instance of st_context_t
        # value becomes None on close
        self._c_pcxt = pcxt
        self._ptx_location = ptx_location
        self._finalizer = weakref.finalize(self, _release, dll, pcxt, quiet)   # atexit=True by default

    @classmethod
    def create(cls, dll, callback, ptx_location, quiet: bool = False) -> SessionContext:
        pcxt = ctypes.c_void_p()
        code = dll.st_create_context(ctypes.byref(pcxt), callback)
        check_return_code(code)
        
        loc = os.fsencode(ptx_location)
        try:
            code = dll.st_locate_context(pcxt.value, loc)
            check_return_code(code)
        except BaseException:
            _release(dll, pcxt, True)      # original leaked the context on this path
            raise
        
        return cls(dll, pcxt, loc, quiet)

    # api session state

    @property
    def closed(self) -> bool:
        return not self._c_pcxt.value

    @property
    def pcxt(self) -> int:
        value = self._c_pcxt.value
        if not value: raise SessionClosedError
        return value

    # api session lifecycle

    def close(self) -> None:
        # first call frees and returns return code, later calls return None
        code = self._finalizer()
        if code is not None: check_return_code(code)

    def reset(self) -> None:
        code = self._dll.st_reset_context(self.pcxt)
        check_return_code(code)
        
        # st_reset_context clears the stored location, restore it so the optix
        # runner still finds its PTX directory.
        code = self._dll.st_locate_context(self.pcxt, self._ptx_location)
        check_return_code(code)

    def __enter__(self) -> SessionContext:
        return self

    def __exit__(self, *exc) -> None:
        self.close()

class context:
    __slots__ = ('_pdll', '_session')
    
    def __init__(self, pdll, session):
        self._pdll: ctypes.CDLL = pdll
        self._session: SessionContext = session