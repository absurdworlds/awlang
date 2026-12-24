file(GLOB_RECURSE SOURCES *.aw)

add_custom_target(testfiles SOURCES ${SOURCES})

set(TESTS
	syntax/comments.aw
	syntax/operators.aw
	syntax/precedence.aw
	errors/invalid_decls.aw
	errors/not_allowed_here.aw
	errors/not_implemented_yet.aw
	errors/recovery.aw
	errors/pointer_nonzero_init.aw
	errors/float_to_integer.aw
	codegen/array.aw
	codegen/array_of_structs.aw
	codegen/function.aw
	codegen/pointer_null_init.aw
	modules/main.aw
)

set(EXPECT_TESTS
	syntax/as.aw
	syntax/if.aw
	syntax/struct.aw
	syntax/subscript.aw
	codegen/chain.aw
	codegen/pointer.aw
	codegen/literal_types.aw
	codegen/negation.aw
	codegen/comparison.aw
	codegen/return.aw
	codegen/conversion.aw
)

set(NEGATIVE_TESTS
	errors/invalid_decls.aw
	errors/not_allowed_here.aw
	errors/not_implemented_yet.aw
	errors/recovery.aw
	errors/pointer_nonzero_init.aw
	errors/float_to_integer.aw
)

set(ERROR_TESTS
	errors/reference_location.aw
	errors/type_location.aw
	errors/type_mismatch.aw
	errors/missing_return.aw
	errors/implicit_return.aw
	errors/module_location.aw
)

option(AWSCRIPT_NIY_TESTS "Run tests for NIY functionality" OFF)
if (AWSCRIPT_NIY_TESTS)
	list(APPEND TESTS
		errors/linebreaks.aw)
	list(APPEND NEGATIVE_TESTS
		errors/linebreaks.aw)
endif()

find_package(Python3 REQUIRED COMPONENTS Interpreter)
foreach (test ${EXPECT_TESTS})
	get_filename_component(name ${test} NAME_WE)
	add_test (
		NAME ${test}
		COMMAND ${Python3_EXECUTABLE}
			${CMAKE_CURRENT_SOURCE_DIR}/run_expect_test.py
			$<TARGET_FILE:awscriptc>
			${CMAKE_CURRENT_SOURCE_DIR}/${test}
			${CMAKE_CURRENT_BINARY_DIR}/${name}_expect
	)
	set_property(TEST ${test} PROPERTY TIMEOUT 5)
endforeach()

foreach (test ${ERROR_TESTS})
	add_test (
		NAME ${test}
		COMMAND ${Python3_EXECUTABLE}
			${CMAKE_CURRENT_SOURCE_DIR}/run_error_test.py
			$<TARGET_FILE:awscriptc>
			${CMAKE_CURRENT_SOURCE_DIR}/${test}
	)
	set_property(TEST ${test} PROPERTY TIMEOUT 5)
endforeach()

foreach (test ${TESTS})
	add_test (
		NAME ${test}
		COMMAND awscriptc -n ${test}
		WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
	)
	set_property(TEST ${test} PROPERTY TIMEOUT 3)
endforeach ()

foreach (test ${NEGATIVE_TESTS})
	set_property(TEST ${test} PROPERTY WILL_FAIL TRUE)
endforeach ()
