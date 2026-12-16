#include "dx12_pipeline_layout.hpp"

RHI_PIPELINE_LAYOUT* dx12_pipeline_layout_create(const RHI_PIPELINE_LAYOUT_DESC* const desc) {

	ASSERT_PTR(desc);
	ASSERT_PTR(desc->device);

	DX_DEVICE* device_impl = static_cast<DX_DEVICE*>(desc->device);
	ID3D12Device* i_device = *device_impl;
	ASSERT_PTR(i_device);

	std::vector<D3D12_DESCRIPTOR_RANGE1> descriptor_ranges;
	std::vector<D3D12_DESCRIPTOR_RANGE1> descriptor_ranges_sampler;

	descriptor_ranges.reserve(desc->descriptor_count);
	descriptor_ranges_sampler.reserve(desc->descriptor_count);

	size_t constant_shader_registers_count = 0;
	size_t sampler_shader_registers_count = 0;
	size_t read_only_shader_registers_count = 0;
	size_t rw_shader_registers_count = 0;
	size_t rw_texture_shader_registers_count = 0;
	size_t read_only_texture_shader_registers_count = 0;
	for (size_t i = 0; i < desc->descriptor_count; i++) {

		const RHI_SHADER_DESCRIPTOR_DESC& descriptor = desc->descriptors[i];
		if (descriptor.shader_register_max == 0) {
			continue;
		}
		D3D12_DESCRIPTOR_RANGE_TYPE range_type;
		switch (descriptor.shader_view_type) {
		case shader_view_type_bvh_buffer:
		case shader_view_type_read_only_buffer:
			read_only_shader_registers_count += descriptor.shader_register_max;
			range_type = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
			break;
		case shader_view_type_read_only_texture_buffer:
			read_only_texture_shader_registers_count += descriptor.shader_register_max;
			range_type = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
			break;
		case shader_view_type_rw_buffer:
			rw_shader_registers_count += descriptor.shader_register_max;
			range_type = D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
			break;
		case shader_view_type_rw_texture_buffer:
			rw_texture_shader_registers_count += descriptor.shader_register_max;
			range_type = D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
			break;
		case shader_view_type_constant_buffer:
			range_type = D3D12_DESCRIPTOR_RANGE_TYPE_CBV;
			constant_shader_registers_count += descriptor.shader_register_max;
			break;
		case shader_view_type_sampler:
			range_type = D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER;
			sampler_shader_registers_count += descriptor.shader_register_max;
			break;
		default:
			throw std::exception("Resource type not supported %d", (int)descriptor.shader_view_type);
		}

		D3D12_DESCRIPTOR_RANGE1* range = (range_type == D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER)
			? &descriptor_ranges_sampler.emplace_back()
			: &descriptor_ranges.emplace_back();
		range->RangeType = range_type;
		range->BaseShaderRegister = static_cast<UINT>(descriptor.shader_register_start);
		range->NumDescriptors = static_cast<UINT>(descriptor.shader_register_max);
		range->RegisterSpace = static_cast<UINT>(descriptor.space_index);
		range->Flags = D3D12_DESCRIPTOR_RANGE_FLAG_DESCRIPTORS_VOLATILE;
		range->OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;
	}

	std::vector<D3D12_ROOT_PARAMETER1> root_params;
	if (descriptor_ranges.size() > 0) {

		D3D12_ROOT_PARAMETER1& root_parameter = root_params.emplace_back();
		root_parameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
		root_parameter.DescriptorTable.NumDescriptorRanges = static_cast<UINT>(descriptor_ranges.size());
		root_parameter.DescriptorTable.pDescriptorRanges = descriptor_ranges.data();
		root_parameter.ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
	}
	if (descriptor_ranges_sampler.size() > 0) {

		D3D12_ROOT_PARAMETER1& root_parameter = root_params.emplace_back();
		root_parameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
		root_parameter.DescriptorTable.NumDescriptorRanges = static_cast<UINT>(descriptor_ranges_sampler.size());
		root_parameter.DescriptorTable.pDescriptorRanges = descriptor_ranges_sampler.data();
		root_parameter.ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
	}

	D3D12_VERSIONED_ROOT_SIGNATURE_DESC  rootDesc = {};
	rootDesc.Version =
		D3D_ROOT_SIGNATURE_VERSION_1_1;
	rootDesc.Desc_1_1.NumParameters = static_cast<UINT>(root_params.size());
	rootDesc.Desc_1_1.pParameters = root_params.data();
	rootDesc.Desc_1_1.NumStaticSamplers = 0;
	rootDesc.Desc_1_1.pStaticSamplers = nullptr;
	rootDesc.Desc_1_1.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

	Microsoft::WRL::ComPtr<ID3DBlob> error;
	Microsoft::WRL::ComPtr<ID3DBlob> signature;

	ASSERT_HRESULT_SUCCESS(D3D12SerializeVersionedRootSignature(
		&rootDesc,
		&signature,
		&error
	));

	ASSERT_PTR(signature);
	ID3D12RootSignature* i_root_signature = nullptr;
	ASSERT_HRESULT_SUCCESS(i_device->CreateRootSignature(
		0,
		signature->GetBufferPointer(),
		signature->GetBufferSize(),
		IID_PPV_ARGS(&i_root_signature)
	));
	ASSERT_PTR(i_root_signature);
	DX_PIPELINE_LAYOUT* result = new DX_PIPELINE_LAYOUT();
	result->set_handle(i_root_signature);
	result->topology = desc->topology;
	result->surface_format = desc->surface_format;
	result->depth_buffer_format = desc->depth_buffer_format;
	result->constant_shader_registers_count = constant_shader_registers_count;
	result->sampler_shader_registers_count = sampler_shader_registers_count;
	result->read_only_shader_registers_count = read_only_shader_registers_count;
	result->rw_shader_registers_count = rw_shader_registers_count;
	result->read_only_texture_shader_registers_count = read_only_texture_shader_registers_count;
	result->rw_texture_shader_registers_count = rw_texture_shader_registers_count;
	return result;
}