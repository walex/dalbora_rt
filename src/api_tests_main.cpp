#include "dalbora_rt_api.hpp"
void test_raster_triangle(int timeout = -1);
void test_raster_textured_triangle(int timeout = -1);
void test_rt_triangle(int timeout = -1);
void test_raster_triangle_obj(int timeout = -1);
void test_raster_textured_triangle_obj(int timeout = -1);
void test_rt_triangle_obj(int timeout = -1);
void test_rt_mesh_obj(int timeout = -1);
void test_rt_scene_obj(int timeout = -1);

void test_api(rhi_device_type device_type, int timeout = -1)
{
	// init rhi
	rhi_init(device_type);
	
	// raster triangle
	test_raster_triangle(timeout);

	// raster textured triangle
	test_raster_textured_triangle(timeout);

	// rt triangle
	test_rt_triangle(timeout);

	// end rhi
	rhi_end();
}


void test_objects(rhi_device_type device_type, int timeout = -1) {

	// init rhi
	rhi_init(device_type);
	
//	test_raster_triangle_obj(timeout);

	//test_raster_textured_triangle_obj(timeout);
	
//	test_rt_triangle_obj(timeout);
	
	test_rt_mesh_obj(timeout);

//	test_rt_scene_obj(timeout);

	// end rhi
	rhi_end();
}

int main(int UNUSED_PARAM(argc), char *UNUSED_PARAM(argv[]))
{

	//test_api(rhi_device_type_dx12, 3);
	//test_api(rhi_device_type_vulkan, 3);

	test_objects(rhi_device_type_dx12, 5);
	//test_objects(rhi_device_type_vulkan, 2);
	
	return 0;
}