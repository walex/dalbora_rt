#include "dalbora_rt_api.hpp"
void test_raster_triangle(int timeout = -1);
void test_raster_textured_triangle(int timeout = -1);
void test_rt_triangle(int timeout = -1);
void test_raster_triangle_obj(int timeout = -1);
void test_raster_textured_triangle_obj(int timeout = -1);
void test_rt_triangle_obj(int timeout = -1);
void test_rt_mesh_obj(int timeout = -1);
void test_rt_scene_obj(int timeout = -1);

void test_api(rhi_device_type device_type)
{
	// init rhi
	rhi_init(device_type);
	
	// raster triangle
	test_raster_triangle();

	// raster textured triangle
	test_raster_textured_triangle();

	// rt triangle
	test_rt_triangle();

	// end rhi
	rhi_end();
}


void test_objects(rhi_device_type device_type) {

	// init rhi
	rhi_init(device_type);
	
	//test_raster_triangle_obj();

	//test_raster_textured_triangle_obj();

	// test_rt_triangle_obj();
	
	// test_rt_mesh_obj(3);

	// test_rt_scene_obj(3);

	// end rhi
	rhi_end();
}

void test_rt_mesh_cb(rhi_device_type device_type) {

	// init rhi
	rhi_init(device_type);
	
	 test_rt_mesh_obj(3);

	// end rhi
	rhi_end();
}

void test_rt_scene_cb(rhi_device_type device_type) {

	// init rhi
	rhi_init(device_type);

	test_rt_scene_obj(3);

	// end rhi
	rhi_end();
}

int main(int UNUSED_PARAM(argc), char *UNUSED_PARAM(argv[]))
{

	//test_rt_mesh_cb(rhi_device_type_dx12);
	//test_rt_mesh_cb(rhi_device_type_vulkan);

	test_rt_scene_cb(rhi_device_type_dx12);
	test_rt_scene_cb(rhi_device_type_vulkan);
	
	return 0;
}