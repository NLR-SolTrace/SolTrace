from pysoltrace.api.utils import st_function
from pysoltrace.api.session_context import context

##############################################################
# functions for simulation data management thru json strings #
##############################################################
class csv(context):
    @st_function
    def dump(self, filename: str, precision: int = 12) -> None:
        return self._pdll.st_write_results_csv(self._session.pcxt, filename.encode(), precision)
