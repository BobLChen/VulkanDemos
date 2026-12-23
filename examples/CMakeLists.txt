set(launch_dir "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/Monkey/Launch")
if (WIN32)
	set(MainLaunch "${launch_dir}/LaunchWindows.cpp")
elseif (IOS)
	set(MainLaunch "${launch_dir}/LaunchIOS.cpp")
elseif (APPLE)
	set(MainLaunch "${launch_dir}/LaunchMac.cpp")
elseif (UNIX)
	set(MainLaunch "${launch_dir}/LaunchLinux.cpp")
endif()
if (APPLE)
	set_source_files_properties("${MainLaunch}" PROPERTIES COMPILE_FLAGS "-x objective-c++")
endif()

find_package(Threads REQUIRED)

if (NOT APPLE)
	add_library(demo_gltf STATIC
		common/RayTracingScene.cpp common/RayTracingScene.h
		common/tinygltf/tiny_gltf.h common/tinygltf/json.hpp)
	target_link_libraries(demo_gltf PUBLIC Monkey)
	set_target_properties(demo_gltf PROPERTIES FOLDER examples/common)
endif()

# Keep files and link dependencies local to each target. A few lessons share GLSL.
function(add_demo name)
	cmake_parse_arguments(DEMO "NO_APPLE;NO_SHADERS;THREADS;RAY_TRACING" "SHADERS" "" ${ARGN})
	if (APPLE AND DEMO_NO_APPLE)
		return()
	endif()

	set(sources ${DEMO_UNPARSED_ARGUMENTS})
	list(TRANSFORM sources PREPEND "${CMAKE_CURRENT_SOURCE_DIR}/${name}/")
	if (DEMO_RAY_TRACING)
		list(APPEND sources "${CMAKE_CURRENT_SOURCE_DIR}/common/RayTracingSync.h")
	endif()
	set(resources)
	if (NOT DEMO_NO_SHADERS)
		if (NOT DEMO_SHADERS)
			set(DEMO_SHADERS "${name}")
		endif()
		file(GLOB_RECURSE resources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/${DEMO_SHADERS}/*")
		source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/assets" PREFIX "Resources" FILES ${resources})
	endif()

	add_executable(${name} ${MainLaunch} ${sources} ${resources})
	set_target_properties(${name} PROPERTIES FOLDER examples)
	target_link_libraries(${name} PRIVATE ${ALL_LIBS})
	if (DEMO_RAY_TRACING AND NOT name STREQUAL "62_RTXRayTracingBasic")
		target_link_libraries(${name} PRIVATE demo_gltf)
	endif()
	if (DEMO_THREADS)
		target_link_libraries(${name} PRIVATE Threads::Threads)
	endif()
	if (WIN32)
		set_target_properties(${name} PROPERTIES WIN32_EXECUTABLE TRUE
			VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:${name}>")
	elseif (IOS)
		set_target_properties(${name} PROPERTIES MACOSX_BUNDLE TRUE RESOURCE "${resources}")
	elseif (APPLE)
		set(vulkan_dir "${CMAKE_SOURCE_DIR}/external/vulkan/macos/etc/vulkan")
		set_target_properties(${name} PROPERTIES XCODE_SCHEME_ENVIRONMENT
			"VK_LAYER_PATH=${vulkan_dir}/explicit_layer.d;VK_ICD_FILENAMES=${vulkan_dir}/icd.d/MoltenVK_icd.json")
	endif()
endfunction()

add_demo(1_HelloIMGUI main.cpp NO_SHADERS)
add_demo(2_Triangle Triangle.cpp)
add_demo(3_DemoBase Triangle.cpp SHADERS 2_Triangle)
add_demo(4_OptimizeBuffer Triangle.cpp SHADERS 2_Triangle)
add_demo(5_OptimizeCommandBuffer Triangle.cpp SHADERS 2_Triangle)
add_demo(6_ImageGUI Triangle.cpp SHADERS 2_Triangle)
add_demo(7_UniformBuffer UniformBuffer.cpp)
add_demo(8_OptimizeVertexIndexBuffer Triangle.cpp SHADERS 2_Triangle)
add_demo(9_LoadMesh 9_LoadMesh.cpp)
add_demo(10_Pipelines Pipelines.cpp)
add_demo(11_Texture Texture.cpp)
add_demo(12_PushConstants PushConstants.cpp)
add_demo(13_DynamicUniformBuffer DynamicUniformBuffer.cpp)
add_demo(14_TextureArray TextureArray.cpp)
add_demo(15_Texture3D Texture3D.cpp)
add_demo(16_OptimizeShaderAndLayout OptimizeShaderAndLayout.cpp)

add_demo(17_InputAttachments InputAttachments.cpp)
add_demo(18_DeferredShading DeferredShading.cpp)
add_demo(19_OptimizeDeferredShading OptimizeDeferredShading.cpp)
add_demo(20_Material MaterialDemo.cpp)
add_demo(21_Stencil StencilDemo.cpp)
add_demo(22_RenderTarget RenderTargetDemo.cpp)
add_demo(23_OptimizeRenderTarget OptimizeRenderTarget.cpp SHADERS 22_RenderTarget)
add_demo(24_EdgeDetect EdgeDetectDemo.cpp)
add_demo(25_Bloom BloomDemo.cpp)

add_demo(26_SkeletonMatrix4x4 SkeletonMatrix4x4Demo.cpp)
add_demo(27_SkeletonPackIndexWeight SkeletonPackIndexWeightDemo.cpp)
add_demo(28_SkeletonQuat SkeletonQuatDemo.cpp)
add_demo(29_SkinInTexture SkinInTextureDemo.cpp)
add_demo(30_SkinInstance SkinInstanceDemo.cpp)
add_demo(31_MSAA MSAADemo.cpp)
add_demo(32_FXAA FXAADemo.cpp)
add_demo(33_InstanceDraw InstanceDrawDemo.cpp)

add_demo(34_SimpleShadow SimpleShadowDemo.cpp)
add_demo(35_PCFShadow PCFShadowDemo.cpp)
add_demo(36_OmniShadow OmniShadowDemo.cpp NO_APPLE)
add_demo(37_CascadedShadow CascadedShadowDemo.cpp)
add_demo(38_IndirectDraw IndirectDrawDemo.cpp)
add_demo(39_OcclusionQueries OcclusionQueryDemo.cpp NO_APPLE)
add_demo(40_QueryStatistics QueryStatisticsDemo.cpp NO_APPLE)

add_demo(41_ComputeShader ComputeShaderDemo.cpp)
add_demo(42_OptimizeComputeShader OptimizeComputeShaderDemo.cpp)
add_demo(43_ComputeParticles ComputeParticlesDemo.cpp)
add_demo(44_ComputeRaytracing ComputeRaytracingDemo.cpp NO_APPLE)
add_demo(45_ComputeFrustum ComputeFrustumDemo.cpp)
add_demo(46_GeometryHouse GeometryHouseDemo.cpp NO_APPLE)
add_demo(47_DebugNormal DebugNormalDemo.cpp NO_APPLE)
add_demo(48_GeometryOmniShadow GeometryOmniShadowDemo.cpp NO_APPLE)
add_demo(49_SimpleTessellation SimpleTessellationDemo.cpp NO_APPLE)
add_demo(50_PNTessellation PNTessellationDemo.cpp NO_APPLE)

add_demo(51_Pick PickDemo.cpp)
add_demo(52_HDRPipeline HDRPipelineDemo.cpp)
add_demo(53_SSAO SSAODemo.cpp NO_APPLE)
add_demo(54_ThreadedRendering ThreadedRenderingDemo.cpp THREADS)
add_demo(55_PBR_DirectLighting PBRDirectLightingDemo.cpp)
add_demo(56_PBR_IBL PBRIBLDemo.cpp)
add_demo(57_GodRay GodRayDemo.cpp)
add_demo(58_Imposter ImposterDemo.cpp)
add_demo(59_MotionBlur MotionBlurDemo.cpp)
add_demo(60_DepthPeeling DepthPeelingDemo.cpp)

add_demo(61_CPURayTracing THREADS
	CPURayTracingDemo.cpp
	Runnable.h
	RunnableThread.h
	RunnableThread.cpp
	TaskThread.h
	TaskThread.cpp
	TaskThreadPool.h
	TaskThreadPool.cpp
	ThreadEvent.h
	ThreadEvent.cpp
	ThreadManager.h
	ThreadManager.cpp
	ThreadTask.h
	RayTracing.h
	RayTracing.cpp
	Material.h
	Material.cpp
)
add_demo(62_RTXRayTracingBasic RTXRayTracingStartBasic.cpp NO_APPLE RAY_TRACING)
add_demo(63_RTXRayTracingMesh RTXRayTracingMeshDemo.cpp NO_APPLE RAY_TRACING)
add_demo(64_RTXRayTracingSimple RTXRayTracingSimpleDemo.cpp NO_APPLE RAY_TRACING)
add_demo(65_RTXRayTracingReflection RTXRayTracingReflectionDemo.cpp NO_APPLE RAY_TRACING)
add_demo(66_RTXRayTracingHitGroup RTXRayTracingHitGroupDemo.cpp NO_APPLE RAY_TRACING)
add_demo(67_RTXRayTracingMonteCarlo RTXRayTracingMonteCarloDemo.cpp NO_APPLE RAY_TRACING)
add_demo(68_RTXPathTracing RTXPathTracingDemo.cpp LightData.h NO_APPLE RAY_TRACING)

add_demo(69_TileBasedForwardRendering TileBasedForwardRenderingDemo.cpp)
add_demo(70_SDFFont SDFFontDemo.cpp)
add_demo(71_ShuffleIntrinsics ShuffleIntrinsicsDemo.cpp)
add_demo(72_MeshLOD
	MeshLodDemo.cpp
	meshoptimizer.h
	allocator.cpp
	clusterizer.cpp
	indexcodec.cpp
	indexgenerator.cpp
	overdrawanalyzer.cpp
	overdrawoptimizer.cpp
	simplifier.cpp
	spatialorder.cpp
	stripifier.cpp
	vcacheanalyzer.cpp
	vcacheoptimizer.cpp
	vertexcodec.cpp
	vertexfilter.cpp
	vfetchanalyzer.cpp
	vfetchoptimizer.cpp
)

# Keep the legacy projects on their vendored headers. Only modern lessons use the SDK headers.
if(NOT APPLE)
    option(VULKAN_MODERN "Build the Vulkan 1.3/1.4 feature lessons" ON)
    if(VULKAN_MODERN)
        include(common/modern/Projects.cmake)
    endif()
endif()
