add_executable(LCContentSmokeTest LCContentSmokeTest.cc)
target_link_libraries(LCContentSmokeTest PRIVATE ${PROJECT_NAME}::${PROJECT_NAME})

add_test(NAME LCContentSmokeTest COMMAND LCContentSmokeTest)

add_executable(PfoCreationTest PfoCreationTest.cc)
target_link_libraries(PfoCreationTest PRIVATE ${PROJECT_NAME}::${PROJECT_NAME})

add_test(NAME PfoCreationTest COMMAND PfoCreationTest)
