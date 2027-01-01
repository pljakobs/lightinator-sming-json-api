COMPONENT_SRCDIRS := src
COMPONENT_INCDIRS := include
COMPONENT_DEPENDS := ConfigDB

# Consumers add this file to their ConfigDB schema set when generating the
# persistent/transient model alongside this component.
LIGHTINATOR_JSON_API_SCHEMA := $(COMPONENT_PATH)/schema/connect-api.cfgdb
COMPONENT_VARS += LIGHTINATOR_JSON_API_SCHEMA
export LIGHTINATOR_JSON_API_SCHEMA
