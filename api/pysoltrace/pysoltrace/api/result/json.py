from pysoltrace.api.utils import st_function
from pysoltrace.api.session_context import context

# TODO: for when group results are implemented

##############################################################
# functions for simulation data management thru json strings #
##############################################################
class json(context):
    @st_function
    def dump(self, filename: str, precision: int = 12, indent: int = 4):
        return self._pdll.st_write_group_results_json(self._session.pcxt, filename.encode(), precision, indent)