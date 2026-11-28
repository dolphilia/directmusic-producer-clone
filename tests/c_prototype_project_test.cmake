string(RANDOM LENGTH 16 run_id)
set(test_dir "${CMAKE_CURRENT_BINARY_DIR}/project-roundtrip-${run_id}")
file(MAKE_DIRECTORY "${test_dir}")
set(project "${test_dir}/Roundtrip.pro")

function(run_project_step step)
    execute_process(
        COMMAND "${PROJECT_TEST}" "${step}" "${project}" ${ARGN}
        TIMEOUT 30
        RESULT_VARIABLE result)
    if(NOT result STREQUAL "0")
        message(FATAL_ERROR "Project roundtrip (${step}): ${result}. Test files: ${test_dir}")
    endif()
endfunction()

run_project_step(seed)
set(blocker "${test_dir}/blocked")
file(WRITE "${blocker}" "This file blocks the destination directory.")
run_project_step(edit "${blocker}/Beta.sgp")
file(READ "${blocker}" blocker_contents)
if(NOT blocker_contents STREQUAL "This file blocks the destination directory.")
    message(FATAL_ERROR "Project roundtrip changed the blocked save path. Test files: ${test_dir}")
endif()
run_project_step(verify)

set(persisted_files "Roundtrip.pro" "Alpha.sgp" "Beta.sgp")
foreach(file IN LISTS persisted_files)
    file(SHA256 "${test_dir}/${file}" "before_${file}")
endforeach()
# A sibling .sgp can be found automatically by its document identity.
file(RENAME "${test_dir}/Beta.sgp" "${test_dir}/Beta.held")
run_project_step(recover "${test_dir}/Beta.held" "${test_dir}/Beta.sgp")
foreach(file IN LISTS persisted_files)
    file(SHA256 "${test_dir}/${file}" actual)
    if(NOT actual STREQUAL "${before_${file}}")
        message(FATAL_ERROR "Project roundtrip recovery changed ${file}. Test files: ${test_dir}")
    endif()
endforeach()

file(REMOVE_RECURSE "${test_dir}")
