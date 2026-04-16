#include "ow/render/openglrenderbackend.h"
#include "ow/render/shader.h"

#include <cstdint>
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <cassert>
#include <stdexcept>
#include <spdlog/spdlog.h>

namespace ow::render {


    void GLAPIENTRY MessageCallback( GLenum source,
                 GLenum type,
                 GLuint id,
                 GLenum severity,
                 GLsizei length,
                 const GLchar* message,
                 const void* userParam )
    {
        if(type == GL_DEBUG_TYPE_ERROR){
            //fprintf( stderr, " ** GL ERROR ** type = 0x%x, severity = 0x%x, message = %s\n", type, severity, message);
            spdlog::error("GL ERROR: type = 0x{:x}, severity = 0x{:x}, message = {}", type, severity, message);
            
            assert(false);
        }else{
            //spdlog::info("GL CALLBACK: type = 0x{:x}, severity = 0x{:x}, message = {}", type, severity, message);
            //fprintf( stderr, "GL CALLBACK: type = 0x%x, severity = 0x%x, message = %s\n", type, severity, message);
        }
 
    }


    bool OpenGLRenderBackend::init() const
    {
        glEnable              ( GL_DEBUG_OUTPUT );
        glDebugMessageCallback( MessageCallback, nullptr);

        glCullFace(GL_BACK);
        glEnable(GL_CULL_FACE);
        glFrontFace(GL_CCW);
        glEnable (GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);

        glEnable(GL_MULTISAMPLE);

        return true;
    }

    bool OpenGLRenderBackend::setup_viewport(unsigned int x, unsigned int y, unsigned int width, unsigned int height) const{
        glViewport(x,y, width, height);
        return true;
    }

    bool OpenGLRenderBackend::clear() const
    {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        return true;
    }

    bool OpenGLRenderBackend::buffer_geometry(Batch& batch) const {

        glGenVertexArrays(1, &batch.vao_ref);
        glBindVertexArray(batch.vao_ref);

        GLuint vbo;
        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(batch.mesh.vertices.size())*3*sizeof(float), batch.mesh.vertices.data(), GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

        // upload normals
        GLuint nbo;
        glGenBuffers(1, &nbo);
        glBindBuffer(GL_ARRAY_BUFFER, nbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(batch.mesh.normals.size())*3*sizeof(float), batch.mesh.normals.data(), GL_STATIC_DRAW);

        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

        if(batch.mesh.uvs.size() > 0){
            GLuint tbo;
            glGenBuffers(1, &tbo);
            glBindBuffer(GL_ARRAY_BUFFER, tbo);
            glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(batch.mesh.uvs.size())*2*sizeof(float), batch.mesh.uvs.data(), GL_STATIC_DRAW);

            glEnableVertexAttribArray(2);
            glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
        }

        GLuint ebo;
        glGenBuffers(1, &ebo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(batch.mesh.faces.size())*3*sizeof(short), batch.mesh.faces.data(), GL_STATIC_DRAW); 

        glBindVertexArray(0);

        return true;
    }

    bool OpenGLRenderBackend::prepare_shader(const Shader& shader,  Batch& batch) const{

        batch.shader_ref = glCreateProgram();

        GLuint vertID = glCreateShader(GL_VERTEX_SHADER);
        GLuint fragID = glCreateShader(GL_FRAGMENT_SHADER);
        const char* vertexShaderSourceCStr = shader.get_vertex_shader().c_str();
        const char* fragmentShaderSourceCStr = shader.get_fragment_shader().c_str();
        GLint vertexShaderSourceSize = shader.get_vertex_shader().size();
        assert(vertexShaderSourceSize > 0);
        GLint fragmentShaderSourceSize = shader.get_fragment_shader().size();
        assert(fragmentShaderSourceSize > 0);
        glShaderSource(vertID, 1, &vertexShaderSourceCStr, &vertexShaderSourceSize);
        glShaderSource(fragID, 1, &fragmentShaderSourceCStr, &fragmentShaderSourceSize);

        GLint success;
        glCompileShader(vertID);
        glGetShaderiv(vertID, GL_COMPILE_STATUS, &success);
        if(success == 0){
            GLint infoLogLength;
            glGetShaderiv(vertID, GL_INFO_LOG_LENGTH, &infoLogLength);
            std::vector<GLchar> infoLog(infoLogLength);
            glGetShaderInfoLog(vertID, infoLogLength, nullptr, infoLog.data());
            spdlog::error("failed to compile vertex shader: {}", infoLog.data());
            return false;
        }
        glCompileShader(fragID);
        glGetShaderiv(fragID, GL_COMPILE_STATUS, &success);
        if(success == 0){
            GLint infoLogLength;
            glGetShaderiv(fragID, GL_INFO_LOG_LENGTH, &infoLogLength);
            std::vector<GLchar> infoLog(infoLogLength);
            glGetShaderInfoLog(fragID, infoLogLength, nullptr, infoLog.data());
            spdlog::error("failed to compile fragment shader: {}", infoLog.data());
            return false;
        }


        glAttachShader(batch.shader_ref, vertID);
        glAttachShader(batch.shader_ref, fragID);
        glLinkProgram(batch.shader_ref);
        glGetProgramiv(batch.shader_ref, GL_LINK_STATUS, &success);
        if(success == 0){
            GLint infoLogLength;
            glGetProgramiv(batch.shader_ref, GL_INFO_LOG_LENGTH, &infoLogLength);
            std::vector<GLchar> infoLog(infoLogLength);
            glGetProgramInfoLog(batch.shader_ref, infoLogLength, nullptr, infoLog.data());
            spdlog::error("failed to link shader: {}", infoLog.data());
            return false;
        }
        return true;
    }

    bool OpenGLRenderBackend::set_uniform(const uint32_t shader_ref, const Uniform<float>& uniform) const{
        GLint viewLoc = glGetUniformLocation(shader_ref, uniform.getName().c_str());
        switch(uniform.getType()){
            case UniformType::FLOAT:
                glUniform1fv(viewLoc, 1, uniform.data());
                break;
            case UniformType::VEC2:
                glUniform2fv(viewLoc, 1, uniform.data());
                break;
            case UniformType::VEC3:
                glUniform3fv(viewLoc, 1, uniform.data());
                break;
            case UniformType::MAT3:
                glUniformMatrix3fv(viewLoc, 1, GL_FALSE, uniform.data());
                break;
            case UniformType::MAT4:
                glUniformMatrix4fv(viewLoc, 1, GL_FALSE, uniform.data());
                break;
            default:
                spdlog::error("Unknown uniform type");
                return false;
        }
        return true;
    }

    bool OpenGLRenderBackend::set_uniform(const uint32_t shader_ref, const Uniform<int>& uniform) const{
        GLint viewLoc = glGetUniformLocation(shader_ref, uniform.getName().c_str());
        switch(uniform.getType()){
            case UniformType::FLOAT:
                glUniform1iv(viewLoc, 1, uniform.data());
                break;
            case UniformType::VEC2:
                glUniform2iv(viewLoc, 1, uniform.data());
                break;
            case UniformType::VEC3:
                glUniform3iv(viewLoc, 1, uniform.data());
                break;
            default:
                spdlog::error("Unknown uniform type");
                return false;
        }
        return true;
    }

    bool OpenGLRenderBackend::activate_shader(const Batch& batch) const{
        glUseProgram(batch.shader_ref);
        return true;
    }

    bool OpenGLRenderBackend::deactivate_shader() const{
        glUseProgram(0);
        return true;
    }

    std::optional<Texture> OpenGLRenderBackend::upload_texture(const cg::Image &image) const{
        GLuint textureID;
        glGenTextures(1, &textureID);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, image.get_width(), image.get_height(), 0, GL_RGB, GL_FLOAT, image.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glGenerateMipmap(GL_TEXTURE_2D);
        Texture texture {
            .format = Texture::Format::RGB16F,
            .type = Texture::Type::TEXTURE_2D,
            .texture_ref = textureID,

        };
        return texture;
    }

    std::optional<Texture> OpenGLRenderBackend::create_texture(unsigned int width, unsigned int height, Texture::Format format, Texture::Type type) const {
        GLuint textureID;
        glGenTextures(1, &textureID);
        glBindTexture(GL_TEXTURE_2D, textureID);
        
        Texture texture {
            .format = format,
            .type = type,
            .texture_ref = textureID,
        };
        return texture;

    }


    bool OpenGLRenderBackend::bind_texture(const Texture& texture) const{
        glBindTexture(GL_TEXTURE_2D, texture.texture_ref);
        return true;
    }

    bool OpenGLRenderBackend::unbind_texture() const{
        glBindTexture(GL_TEXTURE_2D, 0);
        return true;
    }

    bool OpenGLRenderBackend::clear_texture(const Texture& texture) const{
        glBindTexture(GL_TEXTURE_2D, texture.texture_ref);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, 1, 1, 0, GL_RGB, GL_FLOAT, nullptr);
        glBindTexture(GL_TEXTURE_2D, 0);
        return true;
    }

    bool OpenGLRenderBackend::set_texture_parameter(const Texture& texture, Texture::Parameter parameter, Texture::ParameterValue value) const{
        glBindTexture(GL_TEXTURE_2D, texture.texture_ref);
        switch(parameter){
            case Texture::Parameter::WRAP_S:
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, static_cast<GLint>(value));
                break;
            case Texture::Parameter::WRAP_T:
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, static_cast<GLint>(value));
                break;
            case Texture::Parameter::MIN_FILTER:
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, static_cast<GLint>(value));
                break;
            case Texture::Parameter::MAG_FILTER:
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, static_cast<GLint>(value));
                break;
            default:
                std::cout << "Unknown texture parameter" << std::endl;
                return false;
        }
        glBindTexture(GL_TEXTURE_2D, 0);
        return true;
    }

     std::optional<Framebuffer> OpenGLRenderBackend::create_framebuffer(const FramebufferSpec& spec) const{
        GLuint framebufferID;
        glGenFramebuffers(1, &framebufferID);

        Framebuffer framebuffer{
            .framebuffer_ref = framebufferID,
            .width = spec.width,
            .height = spec.height
        };

        for(const auto& color_attachment_spec: spec.color_attachments){
            if(color_attachment_spec.source == AttachmentSourceKind::External){
                continue;
            }
            throw std::runtime_error("Not implemented: creating owned framebuffer attachments");
        }

        if(spec.depth_attachment.has_value()){
            if(spec.depth_attachment->source == AttachmentSourceKind::External){
                // we assume the depth attachment is already attached to the framebuffer
                return framebuffer;
            }
            if(spec.depth_attachment->sampleable){
                // Create a depth texture and attach it to the framebuffer
                throw std::runtime_error("Not implemented: creating owned depth attachments");
            }else{
                // Create a depth renderbuffer and attach it to the framebuffer
                glGenRenderbuffers(1, &framebuffer.depth_attachment->texture_ref);
                glBindRenderbuffer(GL_RENDERBUFFER, framebuffer.depth_attachment->texture_ref);
                glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, spec.width, spec.height);
                glBindRenderbuffer(GL_RENDERBUFFER, 0);
                return framebuffer;
            }
        }
        return framebuffer;
     }

     bool OpenGLRenderBackend::bind_framebuffer(const Framebuffer& framebuffer) const{
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer.framebuffer_ref);
        return true;
     }

    bool OpenGLRenderBackend::unbind_framebuffer() const{
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        return true;
    }

    bool OpenGLRenderBackend::bind_color_attachment(const Framebuffer& framebuffer, const Texture& texture, unsigned int attachment_index) const{
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer.framebuffer_ref);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + attachment_index, GL_TEXTURE_2D, texture.texture_ref, 0);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        return true;
    }
    
    bool OpenGLRenderBackend::draw(const Batch& batch) const{
        glBindVertexArray(batch.vao_ref);

        glDrawElements(GL_TRIANGLES, batch.mesh.faces.size()*3, GL_UNSIGNED_SHORT, nullptr);

        glBindVertexArray(0);

        return true;
    }
}
