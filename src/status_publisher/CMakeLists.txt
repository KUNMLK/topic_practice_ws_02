cmake_minimum_required(VERSION 3.8)
project(status_publisher)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(status_interfaces REQUIRED)

# ==============================================================================
# 新增部分：编译和链接你的 C++ 节点
# ==============================================================================

# 1. 添加一个可执行文件
#    第一个参数 "sys_status_publisher_node" 是你给可执行文件起的名字。
#    第二个参数 "src/sys_status_publisher.cpp" 是你的源代码文件路径。
#    （请确保你的 .cpp 文件路径和名称与这里一致，或者进行相应修改）
add_executable(sys_status_publisher_node src/sys_status_publisher.cpp)

# 2. 为这个可执行文件指定需要链接的库
ament_target_dependencies(
  sys_status_publisher_node
  rclcpp
  status_interfaces
)

# 4. 安装规则：将可执行文件安装到安装目录下的 lib/${PROJECT_NAME} 文件夹中
install(TARGETS
  sys_status_publisher_node
  DESTINATION lib/${PROJECT_NAME}
)

# ==============================================================================
# 新增部分结束
# ==============================================================================

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  # the following line skips the linter which checks for copyrights
  # comment the line when a copyright and license is added to all source files
  set(ament_cmake_copyright_FOUND TRUE)
  # the following line skips cpplint (only works in a git repo)
  # comment the line when this package is in a git repo and when
  # a copyright and license is added to all source files
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()

