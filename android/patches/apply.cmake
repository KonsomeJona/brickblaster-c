# Idempotent across ABI builds and reconfiguration; fail if upstream drifts.
find_package(Git REQUIRED)
execute_process(COMMAND "${GIT_EXECUTABLE}" apply --reverse --check "${PATCH}"
    WORKING_DIRECTORY "${SOURCE}" RESULT_VARIABLE already_applied
    OUTPUT_QUIET ERROR_QUIET)
if(NOT already_applied EQUAL 0)
    execute_process(COMMAND "${GIT_EXECUTABLE}" apply "${PATCH}"
        WORKING_DIRECTORY "${SOURCE}" RESULT_VARIABLE result)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "Could not apply BrickBlaster's raylib Android input patch")
    endif()
endif()
