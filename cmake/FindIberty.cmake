# Find Iberty (libiberty)
# Sets:
#   IBERTY_FOUND
#   IBERTY_INCLUDE_DIR
#   IBERTY_LIBRARY

# Under Anaconda, the header is placed in a libiberty subdirectory
find_path(IBERTY_INCLUDE_DIR NAMES libiberty.h PATH_SUFFIXES libiberty)
find_library(IBERTY_LIBRARY NAMES iberty)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(Iberty
  REQUIRED_VARS IBERTY_LIBRARY IBERTY_INCLUDE_DIR
)

mark_as_advanced(IBERTY_INCLUDE_DIR IBERTY_LIBRARY)
