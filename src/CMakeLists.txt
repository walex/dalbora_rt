cmake_minimum_required(VERSION 3.10) # Or your required version

# Enable C/C++ and Assembly languages
project(rtrender)

set(rtrender_VERSION 1.0.0)

# c++ 20 as standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# system architecture
if(CMAKE_SYSTEM_PROCESSOR MATCHES "(x86_64|AMD64|amd64)")
    set(ARCH "x64")
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "(i386|i686|X86|x86)")
    set(ARCH "x86")
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "(arm64|aarch64|ARM64)")
    set(ARCH "arm64")
else()
	message(FATAL_ERROR "system architecture not supported")
endif()

# settings for gnu and clang compilers (used on linux and android)
if (CMAKE_COMPILER_IS_GNUCC OR CMAKE_COMPILER_IS_GNUXX OR "${CMAKE_CXX_COMPILER_ID}" STREQUAL "Clang" )

	if (${CMAKE_BUILD_TYPE} MATCHES "Debug")

		add_definitions(-DDEBUG)
	else (${CMAKE_BUILD_TYPE} MATCHES "Release")
	
		add_definitions(-DNDEBUG)
	endif (${CMAKE_BUILD_TYPE} MATCHES "Debug")
	 
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall")
	
endif (CMAKE_COMPILER_IS_GNUCC OR CMAKE_COMPILER_IS_GNUXX OR "${CMAKE_CXX_COMPILER_ID}" STREQUAL "Clang" )

# settings for ms compiler
if (MSVC)
	
	set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} /W4 /DDEBUG /EHsc")
	set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /W4 /EHsc")		
	add_compile_options(/MP) # multi process compilation
	add_compile_options(/Zc:__cplusplus) # get C++ version
endif (MSVC)

#set(SOURCE_GROUP_EXCLUDE_FILES ";")

add_subdirectory(./core)
add_subdirectory(./os)
add_subdirectory(./rhi)
add_subdirectory(./api)
add_subdirectory(./loaders)
add_subdirectory(./tests)
add_subdirectory(./third_party)

set (RT_HLSL_DIR ./shaders)

set(RT_RENDER_HEADERS ${CORE_HEADERS} ${OS_HEADERS} ${RHI_HEADERS} ${THIRD_PARTY_HEADERS} ${SCENE_LOADERS_HEADERS})
set(RT_RENDER_SOURCES ${CORE_SOURCES} ${OS_SOURCES} ${RHI_SOURCES} ${THIRD_PARTY_SOURCES} ${SCENE_LOADERS_SOURCES})
set(RT_RENDER_INCLUDE_DIRS ${CMAKE_CURRENT_SOURCE_DIR} ${API_INCLUDE_DIRS} ${CORE_INCLUDE_DIRS} ${OS_INCLUDE_DIRS} ${RHI_INCLUDE_DIRS} ${THIRD_PARTY_INCLUDE_DIRS} ${RT_HLSL_DIR} ${SCENE_LOADERS_INCLUDE_DIRS} )

set(LINK_LIBS ${RHI_LIBS})

# Find all HLSL files in tests directory
file(GLOB HLSL_FILES "${CMAKE_CURRENT_SOURCE_DIR}/shaders/*.hlsl")

add_executable(rtrender engine_test_main.cpp ${API_HEADERS} 
${RT_RENDER_SOURCES} ${RT_RENDER_HEADERS})

target_include_directories(rtrender PRIVATE ${RT_RENDER_INCLUDE_DIRS})
target_link_libraries(rtrender PRIVATE ${LINK_LIBS})

if (MSVC)
    add_custom_command(TARGET rtrender POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${DXC_COMPILER_DLL}" $<TARGET_FILE_DIR:rtrender>
    )
endif()

# Copy HLSL files to rtrender output directory
foreach(HLSL_FILE ${HLSL_FILES})
    add_custom_command(TARGET rtrender POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${HLSL_FILE}" $<TARGET_FILE_DIR:rtrender>
    )
endforeach()

add_executable(api_tests api_tests_main.cpp ${API_HEADERS} 
${TEST_SOURCES} ${TEST_HEADERS} 
${RT_RENDER_SOURCES} ${RT_RENDER_HEADERS}
${SCENE_LOADERS_SOURCES} ${SCENE_LOADERS_HEADERS})

target_include_directories(api_tests PRIVATE ${TEST_INCLUDE_DIRS} ${RT_RENDER_INCLUDE_DIRS} ${SCENE_LOADERS_INCLUDE_DIRS})
target_link_libraries(api_tests PRIVATE ${LINK_LIBS})

if (MSVC)
    add_custom_command(TARGET api_tests POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy
        "${DXC_COMPILER_DLL}" $<TARGET_FILE_DIR:api_tests>
    )
endif()

# Copy HLSL files to output directory/shaders
# foreach(HLSL_FILE ${HLSL_FILES})
#     add_custom_command(TARGET api_tests POST_BUILD
#         COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:api_tests>/shaders
#         COMMAND ${CMAKE_COMMAND} -E copy
#         "${HLSL_FILE}" $<TARGET_FILE_DIR:api_tests>/shaders
#     )
# endforeach()

# Definimos la ruta de salida exacta sin referenciar a 'api_tests' para evitar el ciclo
set(OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>")

set(COPY_SHADER_COMMANDS
    COMMAND ${CMAKE_COMMAND} -E make_directory "${OUTPUT_DIR}/shaders"
)

foreach(HLSL_FILE ${HLSL_FILES})
    list(APPEND COPY_SHADER_COMMANDS
        COMMAND ${CMAKE_COMMAND} -E copy "${HLSL_FILE}" "${OUTPUT_DIR}/shaders"
    )
endforeach()

# 1. Creamos el target independiente (sin usar TARGET_FILE_DIR)
add_custom_target(copy_api_tests_shaders ALL
    ${COPY_SHADER_COMMANDS}
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/../dxc/bin/x64/dxcompiler.dll"
        "${OUTPUT_DIR}"
    COMMENT "Copiando shaders HLSL y DLLs al directorio de salida..."
)

# 2. Ahora SÍ podemos hacer que api_tests dependa de él sin error de ciclo
add_dependencies(api_tests copy_api_tests_shaders)


# Copy test_3d_models folder to rtrender output directory
add_custom_command(TARGET api_tests POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/../test_3d_models" $<TARGET_FILE_DIR:api_tests>/test_3d_models
)

set(PROJECT_GROUP_FILES)
set(EXTERNAL_GROUP_FILES)
set(GROUP_FILES ${TEST_SOURCES} ${API_HEADERS} ${RT_RENDER_SOURCES} ${RT_RENDER_HEADERS})
if(RHI_VK_VOLK_FILES)
    list(REMOVE_ITEM GROUP_FILES ${RHI_VK_VOLK_FILES})
endif()
foreach(SOURCE_FILE IN LISTS GROUP_FILES)
    get_filename_component(SOURCE_FILE_ABSOLUTE "${SOURCE_FILE}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    file(RELATIVE_PATH SOURCE_FILE_RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" "${SOURCE_FILE_ABSOLUTE}")
    if(IS_ABSOLUTE "${SOURCE_FILE_RELATIVE}" OR SOURCE_FILE_RELATIVE MATCHES "^\\.\\.(/|$)")
        list(APPEND EXTERNAL_GROUP_FILES "${SOURCE_FILE}")
    else()
        list(APPEND PROJECT_GROUP_FILES "${SOURCE_FILE}")
    endif()
endforeach()

source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${PROJECT_GROUP_FILES})
source_group("External Files" FILES ${EXTERNAL_GROUP_FILES})
if(RHI_VK_VOLK_FILES)
    source_group("rhi\\vk\\volk" FILES ${RHI_VK_VOLK_FILES})
endif()