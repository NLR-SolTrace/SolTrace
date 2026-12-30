import ctypes

from pysoltrace import glue
from pysoltrace.api.utils import st_function
from pysoltrace.api.session_context import context
from pysoltrace.soltrace_structs import group_result

############################################
# functions for grouped simulation results #
############################################
class groups(context):
    @st_function
    def num(self):
        pcount = ctypes.c_uint64()
        code = self._pdll.st_num_groups(self._session.pcxt, 
                                        ctypes.byref(pcount))
        return code, pcount.value

    def __len__(self):
        if not self._pdll or not self._session.pcxt:
            return 0
        return self.num()

    @st_function
    def __call__(self):
        n = self.num()
        if n == 0: return []

        results = (glue.args_group_result * n)(*[group_result(n).ctype for _ in range(n)])
        for r in results: r.previous_group_capacity = n

        code = self._pdll.st_get_grouped_results_data(self._session.pcxt, results, n)

        # TODO: need to make this better, look at annual_NSTTF_analysis.py for group results example
        def get_values(_ctype):
            _dict = _ctype.value
            _dict['absorb_previous_group']   = _dict['absorb_previous_group'][:n]
            _dict['reflect_previous_group']  = _dict['reflect_previous_group'][:n]
            _dict['transmit_previous_group'] = _dict['transmit_previous_group'][:n]
            _dict['virtual_previous_group']  = _dict['virtual_previous_group'][:n]
            return _dict
        return code, [get_values(_) for _ in results]
