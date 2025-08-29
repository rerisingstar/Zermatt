// This has been adapted from the Vulkan tutorial
#include <sstream>

#include <json.hpp>

#include "modules/Starter.hpp"
#include "modules/TextMaker.hpp"
#include "modules/Scene.hpp"
#include "modules/Animations.hpp"

// The uniform buffer object used in this example
struct VertexChar {
	glm::vec3 pos;
	glm::vec3 norm;
	glm::vec2 UV;
	glm::uvec4 jointIndices;
	glm::vec4 weights;
};

struct VertexSimp {
	glm::vec3 pos;
	glm::vec3 norm;
	glm::vec2 UV;
};

struct skyBoxVertex {
	glm::vec3 pos;
};

struct VertexTan {
	glm::vec3 pos;
	glm::vec3 norm;
	glm::vec2 UV;
	glm::vec4 tan;
};

struct GlobalUniformBufferObject {
	alignas(16) glm::vec3 lightDir;
	alignas(16) glm::vec4 lightColor;
	alignas(16) glm::vec3 eyePos;

	// --- 点光源参数 --- 0821
	alignas(16) glm::vec3 pointLightPos;   // 点光源位置
	alignas(16) glm::vec3 pointLightColor; // 点光源颜色
	alignas(4)  float pointLightG;         // 归一化距离 g
	alignas(4)  float pointLightBeta;      // 衰减指数 β
};

struct UniformBufferObjectChar {
	alignas(16) glm::vec4 debug1;
	alignas(16) glm::mat4 mvpMat[65];
	alignas(16) glm::mat4 mMat[65];
	alignas(16) glm::mat4 nMat[65];
};

struct UniformBufferObjectSimp {
	alignas(16) glm::mat4 mvpMat;
	alignas(16) glm::mat4 mMat;
	alignas(16) glm::mat4 nMat;
};

struct skyBoxUniformBufferObject {
	alignas(16) glm::mat4 mvpMat;
};




// MAIN !
class Zermatt : public BaseProject {
	protected:
	// Here you list all the Vulkan objects you need:

	// Descriptor Layouts [what will be passed to the shaders]
	DescriptorSetLayout DSLlocalChar, DSLlocalSimp, DSLlocalPBR, DSLglobal, DSLskyBox;

	// Vertex formants, Pipelines [Shader couples] and Render passes
	VertexDescriptor VDchar;
	VertexDescriptor VDsimp;
	VertexDescriptor VDskyBox;
	VertexDescriptor VDtan;
	RenderPass RP;
	Pipeline Pchar, PsimpObj, PskyBox, P_PBR;
	//*DBG*/Pipeline PDebug;

	// Models, textures and Descriptors (values assigned to the uniforms)
	Scene SC;
	std::vector<VertexDescriptorRef>  VDRs;
	std::vector<TechniqueRef> PRs;
	//*DBG*/Model MS;
	//*DBG*/DescriptorSet SSD;

	// To support animation
	#define N_ANIMATIONS 5

	AnimBlender AB;
	Animations Anim[N_ANIMATIONS];
	SkeletalAnimation SKA;

	// to provide textual feedback
	TextMaker txt;

	// Other application parameters
	float Ar;	// Aspect ratio

	glm::mat4 ViewPrj;
	glm::mat4 World;
	glm::vec3 Pos = glm::vec3(0,0,5);
	glm::vec3 cameraPos;
	float Yaw = glm::radians(0.0f);
	float Pitch = glm::radians(0.0f);
	float Roll = glm::radians(0.0f);

	glm::vec4 debug1 = glm::vec4(0);

	bool fire = false; //0821，我想根据是否点击右键，来改人物的走还是跑的动画，这个变量会在logic里面更新

	// Here you set the main application parameters
	void setWindowParameters() {
		// window size, titile and initial background
		windowWidth = 800;
		windowHeight = 600;
		windowTitle = "Zermatt - Showing animations";
    	windowResizable = GLFW_TRUE;

		// Initial aspect ratio
		Ar = 4.0f / 3.0f;
	}

	// What to do when the window changes size
	void onWindowResize(int w, int h) {
		std::cout << "Window resized to: " << w << " x " << h << "\n";
		Ar = (float)w / (float)h;
		// Update Render Pass
		RP.width = w;
		RP.height = h;

		// updates the textual output
		txt.resizeScreen(w, h);
	}

	// Here you load and setup all your Vulkan Models and Texutures.
	// Here you also create your Descriptor set layouts and load the shaders for the pipelines
	void localInit() {
		// Descriptor Layouts [what will be passed to the shaders]
		DSLglobal.init(this, {
					// this array contains the binding:
					// first  element : the binding number
					// second element : the type of element (buffer or texture)
					// third  element : the pipeline stage where it will be used
					{0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_ALL_GRAPHICS, sizeof(GlobalUniformBufferObject), 1}
				  });

		DSLlocalChar.init(this, {
					// this array contains the binding:
					// first  element : the binding number
					// second element : the type of element (buffer or texture)
					// third  element : the pipeline stage where it will be used
					{0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT, sizeof(UniformBufferObjectChar), 1},
					{1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 1}
				  });

		DSLlocalSimp.init(this, {
					// this array contains the binding:
					// first  element : the binding number
					// second element : the type of element (buffer or texture)
					// third  element : the pipeline stage where it will be used
					{0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT, sizeof(UniformBufferObjectSimp), 1},
					{1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 1},
					{2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 1, 1}
				  });

		DSLskyBox.init(this, {
			{0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT, sizeof(skyBoxUniformBufferObject), 1},
			{1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 1}
		  });

		DSLlocalPBR.init(this, {
					// this array contains the binding:
					// first  element : the binding number
					// second element : the type of element (buffer or texture)
					// third  element : the pipeline stage where it will be used
					{0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT, sizeof(UniformBufferObjectSimp), 1},
					{1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 1},
					{2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 1, 1},
					{3, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 2, 1},
                    {4, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 3, 1}
				  });

		VDchar.init(this, {
				  {0, sizeof(VertexChar), VK_VERTEX_INPUT_RATE_VERTEX}
				}, {
				  {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(VertexChar, pos),
				         sizeof(glm::vec3), POSITION},
				  {0, 1, VK_FORMAT_R32G32B32_SFLOAT, offsetof(VertexChar, norm),
				         sizeof(glm::vec3), NORMAL},
				  {0, 2, VK_FORMAT_R32G32_SFLOAT, offsetof(VertexChar, UV),
				         sizeof(glm::vec2), UV},
					{0, 3, VK_FORMAT_R32G32B32A32_UINT, offsetof(VertexChar, jointIndices),
				         sizeof(glm::uvec4), JOINTINDEX},
					{0, 4, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(VertexChar, weights),
				         sizeof(glm::vec4), JOINTWEIGHT}
				});

		VDsimp.init(this, {
				  {0, sizeof(VertexSimp), VK_VERTEX_INPUT_RATE_VERTEX}
				}, {
				  {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(VertexSimp, pos),
				         sizeof(glm::vec3), POSITION},
				  {0, 1, VK_FORMAT_R32G32B32_SFLOAT, offsetof(VertexSimp, norm),
				         sizeof(glm::vec3), NORMAL},
				  {0, 2, VK_FORMAT_R32G32_SFLOAT, offsetof(VertexSimp, UV),
				         sizeof(glm::vec2), UV}
				});

		VDskyBox.init(this, {
		  {0, sizeof(skyBoxVertex), VK_VERTEX_INPUT_RATE_VERTEX}
		}, {
		  {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(skyBoxVertex, pos),
				 sizeof(glm::vec3), POSITION}
		});

		VDtan.init(this, {
				  {0, sizeof(VertexTan), VK_VERTEX_INPUT_RATE_VERTEX}
				}, {
				  {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(VertexTan, pos),
				         sizeof(glm::vec3), POSITION},
				  {0, 1, VK_FORMAT_R32G32B32_SFLOAT, offsetof(VertexTan, norm),
				         sizeof(glm::vec3), NORMAL},
				  {0, 2, VK_FORMAT_R32G32_SFLOAT, offsetof(VertexTan, UV),
				         sizeof(glm::vec2), UV},
				  {0, 3, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(VertexTan, tan),
				         sizeof(glm::vec4), TANGENT}
				});

		VDRs.resize(4);
		VDRs[0].init("VDchar",   &VDchar);
		VDRs[1].init("VDsimp",   &VDsimp);
		VDRs[2].init("VDskybox", &VDskyBox);
		VDRs[3].init("VDtan",    &VDtan);

		// initializes the render passes
		RP.init(this);
		// sets the blue sky
		RP.properties[0].clearValue = {0.0f,0.9f,1.0f,1.0f};


		// Pipelines [Shader couples]
		// The last array, is a vector of pointer to the layouts of the sets that will
		// be used in this pipeline. The first element will be set 0, and so on..
		Pchar.init(this, &VDchar, "shaders/PosNormUvTanWeights.vert.spv", "shaders/CookTorranceForCharacter.frag.spv", {&DSLglobal, &DSLlocalChar});

		PsimpObj.init(this, &VDsimp, "shaders/SimplePosNormUV.vert.spv", "shaders/CookTorrance.frag.spv", {&DSLglobal, &DSLlocalSimp});

		PskyBox.init(this, &VDskyBox, "shaders/SkyBoxShader.vert.spv", "shaders/SkyBoxShader.frag.spv", {&DSLskyBox});
		PskyBox.setCompareOp(VK_COMPARE_OP_LESS_OR_EQUAL);
		PskyBox.setCullMode(VK_CULL_MODE_BACK_BIT);
		PskyBox.setPolygonMode(VK_POLYGON_MODE_FILL);

		P_PBR.init(this, &VDtan, "shaders/SimplePosNormUvTan.vert.spv", "shaders/PBR.frag.spv", {&DSLglobal, &DSLlocalPBR});

		PRs.resize(4);
		PRs[0].init("CookTorranceChar", {
							 {&Pchar, {//Pipeline and DSL for the first pass
								 /*DSLglobal*/{},
								 /*DSLlocalChar*/{
										/*t0*/{true,  0, {}}// index 0 of the "texture" field in the json file
									 }
									}}
							  }, /*TotalNtextures*/1, &VDchar);
		PRs[1].init("CookTorranceNoiseSimp", {
							 {&PsimpObj, {//Pipeline and DSL for the first pass
								 /*DSLglobal*/{},
								 /*DSLlocalSimp*/{
										/*t0*/{true,  0, {}},// index 0 of the "texture" field in the json file
										/*t1*/{true,  1, {}} // index 1 of the "texture" field in the json file
									 }
									}}
							  }, /*TotalNtextures*/2, &VDsimp);
		PRs[2].init("SkyBox", {
							 {&PskyBox, {//Pipeline and DSL for the first pass
								 /*DSLskyBox*/{
										/*t0*/{true,  0, {}}// index 0 of the "texture" field in the json file
									 }
									}}
							  }, /*TotalNtextures*/1, &VDskyBox);
		PRs[3].init("PBR", {
							 {&P_PBR, {//Pipeline and DSL for the first pass
								 /*DSLglobal*/{},
								 /*DSLlocalPBR*/{
										/*t0*/{true,  0, {}},// index 0 of the "texture" field in the json file
										/*t1*/{true,  1, {}},// index 1 of the "texture" field in the json file
										/*t2*/{true,  2, {}},// index 2 of the "texture" field in the json file
										/*t3*/{true,  3, {}}// index 3 of the "texture" field in the json file
									 }
									}}
							  }, /*TotalNtextures*/4, &VDtan);

		// Models, textures and Descriptors (values assigned to the uniforms)

		// sets the size of the Descriptor Set Pool
		DPSZs.uniformBlocksInPool = 3;
		DPSZs.texturesInPool = 4;
		DPSZs.setsInPool = 3;

std::cout << "\nLoading the scene\n\n";
		if(SC.init(this, /*Npasses*/1, VDRs, PRs, "assets/models/scene.json") != 0) {
			std::cout << "ERROR LOADING THE SCENE\n";
			exit(0);
		}
		// initializes animations
		for(int ian = 0; ian < N_ANIMATIONS; ian++) {
			Anim[ian].init(*SC.As[ian]);
		}
		AB.init({{0,32,0.0f,0}, {0,16,0.0f,1}, {0,263,0.0f,2}, {0,83,0.0f,3}, {0,16,0.0f,4}});
		//AB.init({{0,31,0.0f}});
		SKA.init(Anim, 5, "Armature|mixamo.com|Layer0", 0);

		// initializes the textual output
		txt.init(this, windowWidth, windowHeight);

		// submits the main command buffer
		submitCommandBuffer("main", 0, populateCommandBufferAccess, this);

		// Prepares for showing the FPS count
		txt.print(1.0f, 1.0f, "FPS:",1,"CO",false,false,true,TAL_RIGHT,TRH_RIGHT,TRV_BOTTOM,{1.0f,0.0f,0.0f,1.0f},{0.8f,0.8f,0.0f,1.0f});
	}

	// Here you create your pipelines and Descriptor Sets!
	void pipelinesAndDescriptorSetsInit() {
		// creates the render pass
		RP.create();

		// This creates a new pipeline (with the current surface), using its shaders for the provided render pass
		Pchar.create(&RP);
		PsimpObj.create(&RP);
		PskyBox.create(&RP);
		P_PBR.create(&RP);

		SC.pipelinesAndDescriptorSetsInit();
		txt.pipelinesAndDescriptorSetsInit();
	}

	// Here you destroy your pipelines and Descriptor Sets!
	void pipelinesAndDescriptorSetsCleanup() {
		Pchar.cleanup();
		PsimpObj.cleanup();
		PskyBox.cleanup();
		P_PBR.cleanup();
		RP.cleanup();

		SC.pipelinesAndDescriptorSetsCleanup();
		txt.pipelinesAndDescriptorSetsCleanup();
	}

	// Here you destroy all the Models, Texture and Desc. Set Layouts you created!
	// You also have to destroy the pipelines
	void localCleanup() {
		DSLlocalChar.cleanup();
		DSLlocalSimp.cleanup();
		DSLlocalPBR.cleanup();
		DSLskyBox.cleanup();
		DSLglobal.cleanup();

		Pchar.destroy();
		PsimpObj.destroy();
		PskyBox.destroy();
		P_PBR.destroy();

		RP.destroy();

		SC.localCleanup();
		txt.localCleanup();

		for(int ian = 0; ian < N_ANIMATIONS; ian++) {
			Anim[ian].cleanup();
		}
	}

	// Here it is the creation of the command buffer:
	// You send to the GPU all the objects you want to draw,
	// with their buffers and textures
	static void populateCommandBufferAccess(VkCommandBuffer commandBuffer, int currentImage, void *Params) {
		// Simple trick to avoid having always 'T->'
		// in che code that populates the command buffer!
//std::cout << "Populating command buffer for " << currentImage << "\n";
		Zermatt *T = (Zermatt *)Params;
		T->populateCommandBuffer(commandBuffer, currentImage);
	}
	// This is the real place where the Command Buffer is written
	void populateCommandBuffer(VkCommandBuffer commandBuffer, int currentImage) {

		// begin standard pass
		RP.begin(commandBuffer, currentImage);

		SC.populateCommandBuffer(commandBuffer, 0, currentImage);

		RP.end(commandBuffer);
	}

	// Here is where you update the uniforms.
	// Very likely this will be where you will be writing the logic of your application.
	void updateUniformBuffer(uint32_t currentImage) {
		static bool debounce = false;
		static int curDebounce = 0;

		static bool light_on = false;
		static bool barrel_out = false;

		// ---- 0821 检查玩家和灯的距离 ----
		glm::vec3 latern_Pos = glm::vec3(2.0f, 2.5f, 10.0f);
		float distToLight = glm::length(Pos - latern_Pos);
		// std::cout << distToLight << std::endl;
		bool neartoLight = distToLight < 2.8f;
		// std::cout << neartoLight << "\n";
		if (neartoLight) {
			txt.print(-0.9f, -0.9f, "Press E to turn on/off the streetlight", 9);
		} else {
			txt.print(-0.9f, -0.9f, "", 9);  // 把 slot 9 清空
		}

		//0821 从井里提桶，也是类似的，靠近显示文字，然后可以互动
		glm::vec3 well_Pos = glm::vec3(5.0f, 0.0f, 11.0f);
		float distToWell = glm::length(Pos - well_Pos);
		bool neartoWell = distToWell < 1.0f;
		if (neartoWell) {
			txt.print(-0.9f, -0.9f, "Press Q to pull the barrel out of the well.", 8);
		} else {
			txt.print(-0.9f, -0.9f, "", 8);  // 把 slot 9 清空
		}


		// handle the ESC key to exit the app
		if(glfwGetKey(window, GLFW_KEY_ESCAPE)) {
			glfwSetWindowShouldClose(window, GL_TRUE);
		}

		//0821 如果按e，就关灯或者开灯，用debounce防止闪烁
		if(glfwGetKey(window, GLFW_KEY_E)) {
			if(!debounce) {
				debounce = true;
				curDebounce = GLFW_KEY_E;

				if (neartoLight) {
					light_on = !light_on;
				}

			}
		} else {
			if((curDebounce == GLFW_KEY_E) && debounce) {
				debounce = false;
				curDebounce = 0;
			}
		}

		//0821 按Q，从井中提出桶
		if(glfwGetKey(window, GLFW_KEY_Q)) {
			if(!debounce) {
				debounce = true;
				curDebounce = GLFW_KEY_Q;

				if (neartoWell) {
					barrel_out = !barrel_out;
				}

			}
		} else {
			if((curDebounce == GLFW_KEY_Q) && debounce) {
				debounce = false;
				curDebounce = 0;
			}
		}


		if(glfwGetKey(window, GLFW_KEY_1)) {
			if(!debounce) {
				debounce = true;
				curDebounce = GLFW_KEY_1;

				debug1.x = 1.0 - debug1.x;
			}
		} else {
			if((curDebounce == GLFW_KEY_1) && debounce) {
				debounce = false;
				curDebounce = 0;
			}
		}

		if(glfwGetKey(window, GLFW_KEY_2)) {
			if(!debounce) {
				debounce = true;
				curDebounce = GLFW_KEY_2;

				debug1.y = 1.0 - debug1.y;
			}
		} else {
			if((curDebounce == GLFW_KEY_2) && debounce) {
				debounce = false;
				curDebounce = 0;
			}
		}

		if(glfwGetKey(window, GLFW_KEY_P)) {
			if(!debounce) {
				debounce = true;
				curDebounce = GLFW_KEY_P;

				debug1.z = (float)(((int)debug1.z + 1) % 65);
std::cout << "Showing bone index: " << debug1.z << "\n";
			}
		} else {
			if((curDebounce == GLFW_KEY_P) && debounce) {
				debounce = false;
				curDebounce = 0;
			}
		}

		if(glfwGetKey(window, GLFW_KEY_O)) {
			if(!debounce) {
				debounce = true;
				curDebounce = GLFW_KEY_O;

				debug1.z = (float)(((int)debug1.z + 64) % 65);
std::cout << "Showing bone index: " << debug1.z << "\n";
			}
		} else {
			if((curDebounce == GLFW_KEY_O) && debounce) {
				debounce = false;
				curDebounce = 0;
			}
		}

// 		static int curAnim = 0;
// 		if(glfwGetKey(window, GLFW_KEY_SPACE)) {
// 			if(!debounce) {
// 				debounce = true;
// 				curDebounce = GLFW_KEY_SPACE;
//
// 				curAnim = (curAnim + 1) % 5;
// 				AB.Start(curAnim, 0.5);
// std::cout << "Playing anim: " << curAnim << "\n";
// 			}
// 		} else {
// 			if((curDebounce == GLFW_KEY_SPACE) && debounce) {
// 				debounce = false;
// 				curDebounce = 0;
// 			}
// 		}

		// moves the view
		float deltaT = GameLogic();


		// ===== 0821 自动切换动画：Idle/Walk/Run =====
		// 约定：0=Walk, 1=Run, 2=Idle （你说的顺序：第1个走路，第2个跑步，第3个站立）
		const int ANIM_WALK = 0;
		const int ANIM_RUN  = 1;
		const int ANIM_IDLE = 2;

		// 计算“是否在移动”：用上/下一帧位置差除以deltaT得到速度
		static glm::vec3 lastPosForAnim = Pos;                   // 记住上一帧的位置
		float speed = length(Pos - lastPosForAnim) / glm::max(deltaT, 1e-5f);
		lastPosForAnim = Pos;

		bool moving = speed > 0.05f;                             // 移动阈值，可按需调 0.02~0.2

		// 第一次进来强制设为 Idle
		static bool firstFrameAnim = true;
		static int curAnimAuto = ANIM_IDLE;                      // 当前自动动画状态
		if (firstFrameAnim) {
			AB.Start(ANIM_IDLE, 0.0f);                           // 直接切到站立，不要过渡
			curAnimAuto = ANIM_IDLE;
			firstFrameAnim = false;
		}

		// 根据“是否移动 + 是否按住右键 fire”决定目标动画
		int desiredAnim = ANIM_IDLE;
		if (moving) {
			desiredAnim = (this->fire ? ANIM_RUN : ANIM_WALK);   // 按右键=跑，否则走
		} else {
			desiredAnim = ANIM_IDLE;                              // 不动就站立
		}

		// 只有在需要时才触发切换，避免每帧都Start
		if (desiredAnim != curAnimAuto) {
			AB.Start(desiredAnim, 0.25f);                        // 平滑过渡时间可调 0.15~0.35
			curAnimAuto = desiredAnim;
		}

		// updated the animation
		const float SpeedUpAnimFact = 0.85f;
		AB.Advance(deltaT * SpeedUpAnimFact);

		// defines the global parameters for the uniform
		const glm::mat4 lightView = glm::rotate(glm::mat4(1), glm::radians(-30.0f), glm::vec3(0.0f,1.0f,0.0f)) * glm::rotate(glm::mat4(1), glm::radians(-45.0f), glm::vec3(1.0f,0.0f,0.0f));
		const glm::vec3 lightDir = glm::vec3(lightView * glm::vec4(0.0f, 1.0f, 1.0f, 1.0f));

		GlobalUniformBufferObject gubo{};

		gubo.lightDir = lightDir;
		gubo.lightColor = glm::vec4(0.3f, 0.3f, 0.3f, 1.0f);
		gubo.eyePos = cameraPos;
		//0821 加上点光源有关参数
		gubo.pointLightPos = latern_Pos;
		// gubo.pointLightPos = cameraPos;
		gubo.pointLightColor = light_on ? glm::vec3(1.0f, 0.5f, 0.0f) : glm::vec3(0.0f, 0.0f, 0.0f);
		gubo.pointLightG = 5.0f;
		gubo.pointLightBeta = 2.0f;

		// defines the local parameters for the uniforms
		UniformBufferObjectChar uboc{};
		uboc.debug1 = debug1;

		SKA.Sample(AB);
		std::vector<glm::mat4> *TMsp = SKA.getTransformMatrices();

//printMat4("TF[55]", (*TMsp)[55]);

		glm::mat4 AdaptMat =
			glm::scale(glm::mat4(1.0f), glm::vec3(0.01f)) *
			glm::rotate(glm::mat4(1.0f), glm::radians(90.0f), glm::vec3(1.0f,0.0f,0.0f));

		int instanceId;
		// character
		for(instanceId = 0; instanceId < SC.TI[0].InstanceCount; instanceId++) {

			glm::mat4 WorldPlayer = World * AdaptMat;

			for(int im = 0; im < TMsp->size(); im++) {
				uboc.mMat[im]   = WorldPlayer * (*TMsp)[im];
				uboc.mvpMat[im] = ViewPrj * uboc.mMat[im];
				uboc.nMat[im] = glm::inverse(glm::transpose(uboc.mMat[im]));
//std::cout << im << "\t";
//printMat4("mMat", ubo.mMat[im]);
			}

			SC.TI[0].I[instanceId].DS[0][0]->map(currentImage, &gubo, 0); // Set 0
			SC.TI[0].I[instanceId].DS[0][1]->map(currentImage, &uboc, 0);  // Set 1
		}

		UniformBufferObjectSimp ubos{};
		// normal objects
		for(instanceId = 0; instanceId < SC.TI[1].InstanceCount; instanceId++) {
			ubos.mMat   = SC.TI[1].I[instanceId].Wm;
			ubos.mvpMat = ViewPrj * ubos.mMat;
			ubos.nMat   = glm::inverse(glm::transpose(ubos.mMat));

			SC.TI[1].I[instanceId].DS[0][0]->map(currentImage, &gubo, 0); // Set 0
			SC.TI[1].I[instanceId].DS[0][1]->map(currentImage, &ubos, 0);  // Set 1
		}
		// std::cout << SC.TI[1].InstanceCount;

		// skybox pipeline
		skyBoxUniformBufferObject sbubo{};
		sbubo.mvpMat = ViewPrj * glm::translate(glm::mat4(1), cameraPos) * glm::scale(glm::mat4(1), glm::vec3(100.0f));
		SC.TI[2].I[0].DS[0][0]->map(currentImage, &sbubo, 0);

		// PBR objects
		int final_instanceID = barrel_out ? SC.TI[3].InstanceCount : SC.TI[3].InstanceCount - 1;
		for(instanceId = 0; instanceId < final_instanceID; instanceId++) {

			ubos.mMat   = SC.TI[3].I[instanceId].Wm;
			ubos.mvpMat = ViewPrj * ubos.mMat;
			ubos.nMat   = glm::inverse(glm::transpose(ubos.mMat));

			SC.TI[3].I[instanceId].DS[0][0]->map(currentImage, &gubo, 0); // Set 0
			SC.TI[3].I[instanceId].DS[0][1]->map(currentImage, &ubos, 0);  // Set 1
		}


		// updates the FPS
		static float elapsedT = 0.0f;
		static int countedFrames = 0;

		countedFrames++;
		elapsedT += deltaT;
		if(elapsedT > 1.0f) {
			float Fps = (float)countedFrames / elapsedT;

			std::ostringstream oss;
			oss << "FPS: " << Fps << "\n";

			txt.print(1.0f, 1.0f, oss.str(), 1, "CO", false, false, true,TAL_RIGHT,TRH_RIGHT,TRV_BOTTOM,{1.0f,0.0f,0.0f,1.0f},{0.8f,0.8f,0.0f,1.0f});

			elapsedT = 0.0f;
		    countedFrames = 0;
		}

		txt.updateCommandBuffer();
	}

	float GameLogic() {
		// Parameters
		// Camera FOV-y, Near Plane and Far Plane
		const float FOVy = glm::radians(45.0f); //垂直方向视野大小
		const float nearPlane = 0.1f; //距离小于0.1的物体不会渲染
		const float farPlane = 300.f; //距离大于300的也不会渲染
		// Player starting point
		const glm::vec3 StartingPosition = glm::vec3(0.0, 0.0, 5); //玩家一开始的世界坐标
		// Camera target height and distance
		static float camHeight = 1.5;
		static float camDist = 5; //相机和玩家的相对位置，我这里直接用第1️人称，所以没什么用
		// Camera Pitch limits
		const float minPitch = glm::radians(-8.75f);
		const float maxPitch = glm::radians(180.0f); //相机向上和向下的最大角度，老师最大设置的60，我觉得有点小了，都看不到房顶
		// Rotation and motion speed
		const float ROT_SPEED = glm::radians(120.0f); //相机左右转的快慢
		const float MOVE_SPEED_BASE = 5.0f;
		const float MOVE_SPEED_RUN  = 10.0f; //走路和跑步速度，我也改快了
		const float ZOOM_SPEED = MOVE_SPEED_BASE * 1.5f;
		const float MAX_CAM_DIST =  7.5;
		const float MIN_CAM_DIST =  1.5; //第一人称，这三个也没用

		// Integration with the timers and the controllers
		float deltaT; //上一帧到这一帧的时间间隔（秒）。控制移动时要乘 deltaT，保证无论 FPS 高低，速度都一样
		glm::vec3 m = glm::vec3(0.0f), r = glm::vec3(0.0f); //移动和旋转向量，左右上下前后移动，左右上下前后旋转
		bool fire = false;
		getSixAxis(deltaT, m, r, fire); //捕捉我控制器的信息，也就是说m和r里的信息，都是我用控制器输入的
		// std::cout << fire << std::endl;
		this->fire = fire; //在上面的渲染过程中，用来控制人物的动画
		float MOVE_SPEED = fire ? MOVE_SPEED_RUN : MOVE_SPEED_BASE;


		// Game Logic implementation
		// Current Player Position - statc variable make sure its value remain unchanged in subsequent calls to the procedure
		static glm::vec3 Pos = StartingPosition; //当前位置，static是只有在第一次调用这个函数的时候才会赋值，第二次就保持在上一次的值了
		static glm::vec3 oldPos; //上一帧玩家的位置
		static int currRunState = 1;

/*		camDist = camDist - m.y * ZOOM_SPEED * deltaT;
		camDist = camDist < MIN_CAM_DIST ? MIN_CAM_DIST :
				 (camDist > MAX_CAM_DIST ? MAX_CAM_DIST : camDist);*/
		camDist = (MIN_CAM_DIST + MIN_CAM_DIST) / 2.0f; //相机缩放，先不管

		// To be done in the assignment
		ViewPrj = glm::mat4(1); //给着色器shader的，最终的视图投影矩阵 projection x view
		World = glm::mat4(1); //玩家和物体的世界矩阵

		oldPos = Pos;

		static float Yaw = glm::radians(180.0f); //相机的 水平旋转角度（绕 Y 轴）,改这个数字就是更改初始左右朝向
		static float Pitch = glm::radians(0.0f); //俯仰角度
		static float relDir = glm::radians(0.0f);
		static float dampedRelDir = glm::radians(0.0f); //这两个都是控制角色朝向的，我现在第一人称，用不到
		static glm::vec3 dampedCamPos = StartingPosition;

		// World
		// Position
		glm::vec3 ux = glm::rotate(glm::mat4(1.0f), Yaw, glm::vec3(0,1,0)) * glm::vec4(1,0,0,1);
		glm::vec3 uz = glm::rotate(glm::mat4(1.0f), Yaw, glm::vec3(0,1,0)) * glm::vec4(0,0,-1,1);
		Pos = Pos + MOVE_SPEED * m.x * ux * deltaT;
		Pos = Pos - MOVE_SPEED * m.z * uz * deltaT;
		/*
		 *1. Pos是玩家的世界坐标位置
		 *2. m中的xyz，都是从键盘捕捉到的，相对于玩家当前方向的前后左右输入方向
		 *3. 但是m中的xyz的坐标轴和世界坐标轴不一样
		 *4. ux和uz就是m中的xyz换算以后，世界坐标里面的，玩家的前方向和右方向
		 */

		camHeight += MOVE_SPEED * m.y * deltaT;
		// Rotation
		Yaw = Yaw - ROT_SPEED * deltaT * r.y;
		Pitch = Pitch - ROT_SPEED * deltaT * r.x;
		Pitch  =  Pitch < minPitch ? minPitch :
				   (Pitch > maxPitch ? maxPitch : Pitch); //控制相机旋转


		float ef = exp(-10.0 * deltaT);
		// Rotational independence from view with damping
		if(glm::length(glm::vec3(m.x, 0.0f, m.z)) > 0.001f) {
			relDir = Yaw + atan2(m.x, m.z);
			dampedRelDir = dampedRelDir > relDir + 3.1416f ? dampedRelDir - 6.28f :
						   dampedRelDir < relDir - 3.1416f ? dampedRelDir + 6.28f : dampedRelDir;
		}
		dampedRelDir = ef * dampedRelDir + (1.0f - ef) * relDir; //第一人称不用看

		// Final world matrix computaiton
		World = glm::translate(glm::mat4(1), Pos) * glm::rotate(glm::mat4(1.0f), dampedRelDir, glm::vec3(0,1,0));



		// Projection
		glm::mat4 Prj = glm::perspective(FOVy, Ar, nearPlane, farPlane);
		Prj[1][1] *= -1;

		// View
		// Target
		glm::vec3 target = Pos + glm::vec3(0.0f, camHeight, 0.0f);

		// Camera position, depending on Yaw parameter, but not character direction
		glm::mat4 camWorld = glm::translate(glm::mat4(1), Pos) * glm::rotate(glm::mat4(1.0f), Yaw, glm::vec3(0,1,0));
		cameraPos = camWorld * glm::vec4(0.0f, camHeight + camDist * sin(Pitch), camDist * cos(Pitch), 1.0);
		// Damping of camera
		dampedCamPos = ef * dampedCamPos + (1.0f - ef) * cameraPos;

		glm::mat4 View = glm::lookAt(dampedCamPos, target, glm::vec3(0,1,0));

		ViewPrj = Prj * View;

		float vel = length(Pos - oldPos) / deltaT;

		if(vel < 0.2) {
			if(currRunState != 1) {
				currRunState = 1;
			}
		} else if(vel < 3.5) {
			if(currRunState != 2) {
				currRunState = 2;
			}
		} else {
			if(currRunState != 3) {
				currRunState = 3;
			}
		}

		//0821 更新类里面的Pos位置，因为两个Pos不是一个变量，在渲染的时候Pos会一直不动
		this->Pos = Pos;

		return deltaT;
	}
};


// This is the main: probably you do not need to touch this!
int main() {
    Zermatt app;

    try {
        app.run();
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}