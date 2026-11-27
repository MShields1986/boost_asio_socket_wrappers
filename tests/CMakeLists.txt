find_package(GTest REQUIRED)

add_executable(test_udp_client test_udp_client.cpp)
target_link_libraries(test_udp_client BoostSocketWrappers GTest::GTest GTest::Main)
add_test(NAME UdpClientTests COMMAND test_udp_client)

add_executable(test_tcp test_tcp.cpp)
target_link_libraries(test_tcp BoostSocketWrappers GTest::GTest GTest::Main)
add_test(NAME TcpTests COMMAND test_tcp)

# So a receive that is never woken fails the run rather than hanging it
set_tests_properties(UdpClientTests TcpTests PROPERTIES TIMEOUT 300)
