//
// Created by Victor  on 06/05/2026.
//


module;

#include <vulkan/vulkan.hpp>
#include <iostream>
#include <slang/slang.h>
#include <slang/slang-com-ptr.h>


export module vulkan.shader;
import vulkan.common;


export class ShaderLoader {
private:
    Slang::ComPtr<slang::IGlobalSession> globalSession;
    Slang::ComPtr<slang::ISession> session;

    ShaderLoader() {
        Slang::ComPtr<slang::IGlobalSession> slangGlobalSession;

        SlangResult result = slang::createGlobalSession(slangGlobalSession.writeRef());

        if (SLANG_FAILED(result)) {
            std::cerr << "Error : Slang Global Session Creation failed!" << std::endl;
        }

        auto slangTargets{
            std::to_array<slang::TargetDesc>({
                {
                    .format = SLANG_SPIRV,
                    .profile = slangGlobalSession->findProfile("spirv_1_4")
                }
            })
        };
        auto slangOptions{
            std::to_array<slang::CompilerOptionEntry>({
                {
                    slang::CompilerOptionName::EmitSpirvDirectly,
                    {slang::CompilerOptionValueKind::Int, 1}
                }
            })
        };
        slang::SessionDesc slangSessionDesc{
            .targets = slangTargets.data(),
            .targetCount = static_cast<SlangInt>(slangTargets.size()),
            .defaultMatrixLayoutMode = SLANG_MATRIX_LAYOUT_COLUMN_MAJOR,
            .compilerOptionEntries = slangOptions.data(),
            .compilerOptionEntryCount = static_cast<uint32_t>(slangOptions.size())
        };
        Slang::ComPtr<slang::ISession> slangSession;
        slangGlobalSession->createSession(slangSessionDesc, slangSession.writeRef());

        globalSession = slangGlobalSession;
        session = slangSession;
    }

public:
    static ShaderLoader &getInstance() {
        static ShaderLoader instance;
        return instance;
    }

    [[nodiscard]] vk::ShaderModule getShaderModule(const vk::Device &device, const std::string &shader_name,
                                                   const std::string &shader_path) const {
        Slang::ComPtr<slang::IModule> slangModule{
            session->loadModuleFromSource(shader_name.c_str(), shader_path.c_str(), nullptr, nullptr)
        };
        std::cout << "Slang module created" << std::endl;
        Slang::ComPtr<ISlangBlob> spirv;
        slangModule->getTargetCode(0, spirv.writeRef());
        std::cout << "Spirv module created" << std::endl;

        vk::ShaderModuleCreateInfo shaderModuleCreateInfo;
        shaderModuleCreateInfo.codeSize = spirv->getBufferSize();
        shaderModuleCreateInfo.pCode = static_cast<const uint32_t *>(spirv->getBufferPointer());
        vk::ShaderModule shaderModule{};
        check(device.createShaderModule(&shaderModuleCreateInfo, nullptr, &shaderModule));
        std::cout << "Shader module created" << std::endl;
        return shaderModule;
    }


    ShaderLoader(const ShaderLoader &) = delete;

    void operator=(const ShaderLoader &) = delete;
};





