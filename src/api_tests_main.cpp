#include "dalbora_rt_api.hpp"
void test_raster_triangle();
void test_raster_textured_triangle();
void test_rt_triangle();
void test_raster_triangle_obj();
void test_raster_textured_triangle_obj();
void test_rt_triangle_obj();
void test_rt_mesh_obj();
void test_rt_scene_obj();

void test_api(rhi_device_type device_type)
{
	// init rhi
	rhi_init(device_type);
	
	// simple platform windows creation
	//test_create_window();

	// swap chain
	//test_swap_chain();

	// raster triangle
	// test_raster_triangle();

	// raster textured triangle
    // test_raster_textured_triangle();

	// rt triangle
	test_rt_triangle();

	// end rhi
	rhi_end();
}


void test_objects(rhi_device_type device_type) {

	// init rhi
	rhi_init(device_type);
	
	//test_raster_triangle_obj();

	// test_raster_textured_triangle_obj();

	// test_rt_triangle_obj();
	
	//test_rt_mesh_obj();

	 test_rt_scene_obj();

	// end rhi
	rhi_end();
}

int main(int UNUSED_PARAM(argc), char *UNUSED_PARAM(argv[]))
{

	test_api(rhi_device_type_dx12);
	//test_api(rhi_device_type_vulkan);
	
	//test_objects(rhi_device_type_vulkan);		
	//test_objects(rhi_device_type_dx12);
	return 0;
}