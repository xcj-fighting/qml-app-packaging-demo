cmake_minimum_required(VERSION 3.19)

project(QmlAppPackagingDemo VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 查找 Qt 依赖
find_package(Qt6 6.5 REQUIRED COMPONENTS
    Quick
    QuickControls2
)

# 初始化 Qt 项目的标准配置
qt_standard_project_setup(REQUIRES 6.5)

# 创建可执行程序
qt_add_executable(appDemo
    main.cpp
)

# 创建 QML 模块
qt_add_qml_module(appDemo
    URI PackagingDemo
    VERSION 1.0

    QML_FILES
        Main.qml
)

# 链接 Qt 模块
target_link_libraries(appDemo
    PRIVATE
        Qt6::Quick
        Qt6::QuickControls2
)

# 安装可执行程序
install(TARGETS appDemo
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# 生成 QML 应用程序部署脚本
qt_generate_deploy_qml_app_script(
    TARGET appDemo
    OUTPUT_SCRIPT deploy_script
)

# 安装时执行部署脚本
install(SCRIPT ${deploy_script})


set(CPACK_PACKAGE_NAME "appDemo")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DIRECTORY "${CMAKE_BINARY_DIR}/package")

if(WIN32)
    # 指定打包格式为 ZIP
    set(CPACK_GENERATOR "ZIP")
    set(CPACK_PACKAGE_FILE_NAME
        "${CPACK_PACKAGE_NAME}-${PROJECT_VERSION}-${CMAKE_BUILD_TYPE}-win"
    )
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    # 指定打包格式为 DEB
    set(CPACK_GENERATOR "DEB")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER
        "xcj <your@email.com>"
    )
    set(CPACK_DEBIAN_FILE_NAME "DEB-DEFAULT")
    # 自动检测并声明 DEB 软件包的共享库依赖
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)

endif()

# 在设置完 CPACK_* 变量后引入 CPack，此时会将当前配置写入 CPackConfig.cmake。
include(CPack)