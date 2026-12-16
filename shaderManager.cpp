///////////////////////////////////////////////////////////////////////////////
// shadermanager.cpp
// ============
// manage the loading and rendering of 3D scenes
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//	Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif

#include <glm/gtx/transform.hpp>

// declaration of global variables
namespace
{
	const char* g_ModelName = "model";
	const char* g_ColorValueName = "objectColor";
	const char* g_TextureValueName = "objectTexture";
	const char* g_UseTextureName = "bUseTexture";
	const char* g_UseLightingName = "bUseLighting";
}

/***********************************************************
 *  SceneManager()
 *
 *  The constructor for the class
 ***********************************************************/
SceneManager::SceneManager(ShaderManager* pShaderManager)
{
	m_pShaderManager = pShaderManager;
	m_basicMeshes = new ShapeMeshes();

	// initialize the texture collection (16 available texture slots)
	for (int i = 0; i < 16; i++)
	{
		m_textureIDs[i].tag = "/0";
		m_textureIDs[i].ID = -1;
	}
	m_loadedTextures = 0;
}

/***********************************************************
 *  ~SceneManager()
 *
 *  The destructor for the class
 ***********************************************************/
SceneManager::~SceneManager()
{
	m_pShaderManager = NULL;
	delete m_basicMeshes;
	m_basicMeshes = NULL;
}

/***********************************************************
 *  CreateGLTexture()
 *
 *  This method is used for loading textures from image files,
 *  configuring the texture mapping parameters in OpenGL,
 *  generating the mipmaps, and loading the read texture into
 *  the next available texture slot in memory.
 ***********************************************************/
bool SceneManager::CreateGLTexture(const char* filename, std::string tag)
{
	int width = 0;
	int height = 0;
	int colorChannels = 0;
	GLuint textureID = 0;

	// indicate to always flip images vertically when loaded
	stbi_set_flip_vertically_on_load(true);

	// try to parse the image data from the specified image file
	unsigned char* image = stbi_load(
		filename,
		&width,
		&height,
		&colorChannels,
		0);

	// if the image was successfully read from the image file
	if (image)
	{
		std::cout << "Successfully loaded image:" << filename << ", width:" << width << ", height:" << height << ", channels:" << colorChannels << std::endl;

		glGenTextures(1, &textureID);
		glBindTexture(GL_TEXTURE_2D, textureID);

		// set the texture wrapping parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		// set texture filtering parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		// if the loaded image is in RGB format
		if (colorChannels == 3)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
		// if the loaded image is in RGBA format - it supports transparency
		else if (colorChannels == 4)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
		else
		{
			std::cout << "Not implemented to handle image with " << colorChannels << " channels" << std::endl;
			return false;
		}

		// generate the texture mipmaps for mapping textures to lower resolutions
		glGenerateMipmap(GL_TEXTURE_2D);

		// free the image data from local memory
		stbi_image_free(image);
		glBindTexture(GL_TEXTURE_2D, 0); // Unbind the texture

		// register the loaded texture and associate it with the special tag string
		m_textureIDs[m_loadedTextures].ID = textureID;
		m_textureIDs[m_loadedTextures].tag = tag;
		m_loadedTextures++;

		return true;
	}

	std::cout << "Could not load image:" << filename << std::endl;

	// Error loading the image
	return false;
}

/***********************************************************
 *  BindGLTextures()
 *
 *  This method is used for binding the loaded textures to
 *  OpenGL texture memory slots.  There are up to 16 slots.
 ***********************************************************/
void SceneManager::BindGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		// bind textures on corresponding texture units
		glActiveTexture(GL_TEXTURE0 + i);
		glBindTexture(GL_TEXTURE_2D, m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  DestroyGLTextures()
 *
 *  This method is used for freeing the memory in all the
 *  used texture memory slots.
 ***********************************************************/
void SceneManager::DestroyGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		glGenTextures(1, &m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  FindTextureID()
 *
 *  This method is used for getting an ID for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureID(std::string tag)
{
	int textureID = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureID = m_textureIDs[index].ID;
			bFound = true;
		}
		else
			index++;
	}

	return(textureID);
}

/***********************************************************
 *  FindTextureSlot()
 *
 *  This method is used for getting a slot index for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureSlot(std::string tag)
{
	int textureSlot = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureSlot = index;
			bFound = true;
		}
		else
			index++;
	}

	return(textureSlot);
}

/***********************************************************
 *  FindMaterial()
 *
 *  This method is used for getting a material from the previously
 *  defined materials list that is associated with the passed in tag.
 ***********************************************************/
bool SceneManager::FindMaterial(std::string tag, OBJECT_MATERIAL& material)
{
	if (m_objectMaterials.size() == 0)
	{
		return(false);
	}

	int index = 0;
	bool bFound = false;
	while ((index < m_objectMaterials.size()) && (bFound == false))
	{
		if (m_objectMaterials[index].tag.compare(tag) == 0)
		{
			bFound = true;
			material.ambientColor = m_objectMaterials[index].ambientColor;
			material.ambientStrength = m_objectMaterials[index].ambientStrength;
			material.diffuseColor = m_objectMaterials[index].diffuseColor;
			material.specularColor = m_objectMaterials[index].specularColor;
			material.shininess = m_objectMaterials[index].shininess;
		}
		else
		{
			index++;
		}
	}

	return(true);
}

/***********************************************************
 *  SetTransformations()
 *
 *  This method is used for setting the transform buffer
 *  using the passed in transformation values.
 ***********************************************************/
void SceneManager::SetTransformations(
	glm::vec3 scaleXYZ,
	float XrotationDegrees,
	float YrotationDegrees,
	float ZrotationDegrees,
	glm::vec3 positionXYZ)
{
	// variables for this method
	glm::mat4 modelView;
	glm::mat4 scale;
	glm::mat4 rotationX;
	glm::mat4 rotationY;
	glm::mat4 rotationZ;
	glm::mat4 translation;

	// set the scale value in the transform buffer
	scale = glm::scale(scaleXYZ);
	// set the rotation values in the transform buffer
	rotationX = glm::rotate(glm::radians(XrotationDegrees), glm::vec3(1.0f, 0.0f, 0.0f));
	rotationY = glm::rotate(glm::radians(YrotationDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
	rotationZ = glm::rotate(glm::radians(ZrotationDegrees), glm::vec3(0.0f, 0.0f, 1.0f));
	// set the translation value in the transform buffer
	translation = glm::translate(positionXYZ);

	modelView = translation * rotationX * rotationY * rotationZ * scale;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setMat4Value(g_ModelName, modelView);
	}
}

/***********************************************************
 *  SetShaderColor()
 *
 *  This method is used for setting the passed in color
 *  into the shader for the next draw command
 ***********************************************************/
void SceneManager::SetShaderColor(
	float redColorValue,
	float greenColorValue,
	float blueColorValue,
	float alphaValue)
{
	// variables for this method
	glm::vec4 currentColor;

	currentColor.r = redColorValue;
	currentColor.g = greenColorValue;
	currentColor.b = blueColorValue;
	currentColor.a = alphaValue;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, false);
		m_pShaderManager->setVec4Value(g_ColorValueName, currentColor);
	}
}

/***********************************************************
 *  SetShaderTexture()
 *
 *  This method is used for setting the texture data
 *  associated with the passed in ID into the shader.
 ***********************************************************/
void SceneManager::SetShaderTexture(
	std::string textureTag)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, true);

		int textureID = -1;
		textureID = FindTextureSlot(textureTag);
		m_pShaderManager->setSampler2DValue(g_TextureValueName, textureID);
	}
}

/***********************************************************
 *  SetTextureUVScale()
 *
 *  This method is used for setting the texture UV scale
 *  values into the shader.
 ***********************************************************/
void SceneManager::SetTextureUVScale(float u, float v)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setVec2Value("UVscale", glm::vec2(u, v));
	}
}

/***********************************************************
 *  SetShaderMaterial()
 *
 *  This method is used for passing the material values
 *  into the shader.
 ***********************************************************/
void SceneManager::SetShaderMaterial(
	std::string materialTag)
{
	if (m_objectMaterials.size() > 0)
	{
		OBJECT_MATERIAL material;
		bool bReturn = false;

		bReturn = FindMaterial(materialTag, material);
		if (bReturn == true)
		{
			m_pShaderManager->setVec3Value("material.ambientColor", material.ambientColor);
			m_pShaderManager->setFloatValue("material.ambientStrength", material.ambientStrength);
			m_pShaderManager->setVec3Value("material.diffuseColor", material.diffuseColor);
			m_pShaderManager->setVec3Value("material.specularColor", material.specularColor);
			m_pShaderManager->setFloatValue("material.shininess", material.shininess);
		}
	}
}

/**************************************************************/
/*** STUDENTS CAN MODIFY the code in the methods BELOW for  ***/
/*** preparing and rendering their own 3D replicated scenes.***/
/*** Please refer to the code in the OpenGL sample project  ***/
/*** for assistance.                                        ***/
/**************************************************************/


/***********************************************************
 *  LoadSceneTextures()
 *
 *  This method loads the texture image files into memory and
 *  binds them to texture slots (up to 16 textures can be loaded).
 *  All images are square, at least 1024 x 1024 pixels, and come
 *  from the course materials. Paths are relative to the project.
 ***********************************************************/
void SceneManager::LoadSceneTextures()
{
	bool bReturn = false;

	bReturn = CreateGLTexture("textures/knife_handle.jpg", "table");   // dark wood, tiled
	bReturn = CreateGLTexture("textures/woodboard.jpg", "board");      // light wood (seamless)
	bReturn = CreateGLTexture("textures/tilesf2.jpg", "mugBody");      // blue mosaic
	bReturn = CreateGLTexture("textures/stainedglass.jpg", "mugHandle");
	bReturn = CreateGLTexture("textures/backdrop.jpg", "wall");

	// after the images are loaded, bind them to the texture slots
	BindGLTextures();
}

/***********************************************************
 *  AddMaterial()
 *
 *  Helper that creates a material from three numbers and
 *  adds it to the list of defined materials.
 *    diffuse   - how strongly the surface reflects diffuse light
 *    specular  - how strongly it reflects specular highlights
 *    shininess - how tight the highlight is (higher = tighter)
 ***********************************************************/
void SceneManager::AddMaterial(const std::string& tag, float diffuse, float specular, float shininess)
{
	OBJECT_MATERIAL material;
	material.ambientColor = glm::vec3(0.3f, 0.3f, 0.3f);
	material.ambientStrength = 0.3f;
	material.diffuseColor = glm::vec3(diffuse, diffuse, diffuse);
	material.specularColor = glm::vec3(specular, specular, specular);
	material.shininess = shininess;
	material.tag = tag;
	m_objectMaterials.push_back(material);
}

/***********************************************************
 *  DefineObjectMaterials()
 *
 *  Defines how each kind of surface reacts to light.
 ***********************************************************/
void SceneManager::DefineObjectMaterials()
{
	AddMaterial("table",   0.80f, 0.35f, 24.0f);  // slightly glossy so light reflects off the plane
	AddMaterial("wall",    0.90f, 0.00f, 1.0f);   // rough, diffuse light only
	AddMaterial("wood",    0.90f, 0.10f, 6.0f);   // cutting board and apple stem: nearly matte
	AddMaterial("fruit",   0.85f, 0.80f, 64.0f);  // shiny apple skin
	AddMaterial("ceramic", 0.90f, 0.25f, 16.0f);  // glazed mug
	AddMaterial("coffee",  0.70f, 0.50f, 48.0f);  // dark liquid surface
	AddMaterial("glass",   0.80f, 0.90f, 96.0f);  // oil bottle: tight, bright highlight
	AddMaterial("plastic", 0.85f, 0.30f, 16.0f);  // bottle cap
	AddMaterial("salt",    0.90f, 0.50f, 48.0f);  // glossy white shaker
}

/***********************************************************
 *  SetupSceneLights()
 *
 *  Turns on custom lighting and configures three lights, all
 *  using the three Phong components (ambient, diffuse and
 *  specular):
 *    0 - point light, warm white key light (front-left, high)
 *    1 - point light, COLORED cool-blue fill light (front-right)
 *    2 - weak directional light from behind so the backs of the
 *        objects do not go dark when the camera moves around
 ***********************************************************/
void SceneManager::SetupSceneLights()
{
	// without this line the scene is drawn with no lighting
	m_pShaderManager->setBoolValue(g_UseLightingName, true);

	// light 0: warm white point light
	m_pShaderManager->setVec3Value("pointLights[0].position", -6.0f, 11.0f, 12.0f);
	m_pShaderManager->setVec3Value("pointLights[0].ambient", 0.30f, 0.29f, 0.26f);
	m_pShaderManager->setVec3Value("pointLights[0].diffuse", 0.95f, 0.90f, 0.80f);
	m_pShaderManager->setVec3Value("pointLights[0].specular", 0.60f, 0.58f, 0.52f);
	m_pShaderManager->setBoolValue("pointLights[0].bActive", true);

	// light 1: cool blue point light (the colored light)
	m_pShaderManager->setVec3Value("pointLights[1].position", 9.0f, 7.0f, 12.0f);
	m_pShaderManager->setVec3Value("pointLights[1].ambient", 0.10f, 0.11f, 0.16f);
	m_pShaderManager->setVec3Value("pointLights[1].diffuse", 0.40f, 0.50f, 0.75f);
	m_pShaderManager->setVec3Value("pointLights[1].specular", 0.20f, 0.25f, 0.35f);
	m_pShaderManager->setBoolValue("pointLights[1].bActive", true);

	// light 2: weak directional light shining toward the front from behind
	m_pShaderManager->setVec3Value("directionalLight.direction", 0.2f, -0.6f, 1.0f);
	m_pShaderManager->setVec3Value("directionalLight.ambient", 0.05f, 0.05f, 0.05f);
	m_pShaderManager->setVec3Value("directionalLight.diffuse", 0.30f, 0.30f, 0.34f);
	m_pShaderManager->setVec3Value("directionalLight.specular", 0.10f, 0.10f, 0.10f);
	m_pShaderManager->setBoolValue("directionalLight.bActive", true);
}

/***********************************************************
 *  PlaceShape()
 *
 *  Reusable helper: sets the scale and position of the next
 *  shape to be drawn (and an optional tilt about the X axis).
 ***********************************************************/
void SceneManager::PlaceShape(glm::vec3 scaleXYZ, glm::vec3 positionXYZ, float xRotationDegrees)
{
	SetTransformations(scaleXYZ, xRotationDegrees, 0.0f, 0.0f, positionXYZ);
}

/***********************************************************
 *  SetFlatSurface()
 *
 *  Reusable helper: gives the next shape a flat color and a
 *  material.
 ***********************************************************/
void SceneManager::SetFlatSurface(float red, float green, float blue, const std::string& materialTag)
{
	SetShaderColor(red, green, blue, 1.0f);
	SetShaderMaterial(materialTag);
}

/***********************************************************
 *  SetTexturedSurface()
 *
 *  Reusable helper: gives the next shape a texture, repeated
 *  uTiles x vTiles times across its surface, and a material.
 ***********************************************************/
void SceneManager::SetTexturedSurface(const std::string& textureTag, float uTiles, float vTiles, const std::string& materialTag)
{
	SetShaderTexture(textureTag);
	SetTextureUVScale(uTiles, vTiles);
	SetShaderMaterial(materialTag);
}

/***********************************************************
 *  PrepareScene()
 *
 *  Loads the textures, materials, lights and shape meshes
 *  needed to render the scene.
 ***********************************************************/
void SceneManager::PrepareScene()
{
	LoadSceneTextures();
	DefineObjectMaterials();
	SetupSceneLights();

	// each mesh is loaded once, no matter how many times it is drawn
	m_basicMeshes->LoadPlaneMesh();
	m_basicMeshes->LoadBoxMesh();
	m_basicMeshes->LoadSphereMesh();
	m_basicMeshes->LoadCylinderMesh();
	m_basicMeshes->LoadTaperedCylinderMesh();
	// thicker tube (0.25) so the mug handle looks solid
	m_basicMeshes->LoadTorusMesh(0.25f);
}

/***********************************************************
 *  RenderTable()
 *
 *  The table: a plane with a dark wood texture, tiled.
 ***********************************************************/
void SceneManager::RenderTable()
{
	PlaceShape(glm::vec3(20.0f, 1.0f, 10.0f), glm::vec3(0.0f, 0.0f, 0.0f));
	SetTexturedSurface("table", 4.0f, 2.0f, "table");
	m_basicMeshes->DrawPlaneMesh();
}

/***********************************************************
 *  RenderWall()
 *
 *  The backdrop: an upright plane at the back of the table.
 ***********************************************************/
void SceneManager::RenderWall()
{
	// rotate the plane 90 degrees about X to stand it upright
	PlaceShape(glm::vec3(20.0f, 1.0f, 10.0f), glm::vec3(0.0f, 9.0f, -10.0f), 90.0f);
	SetTexturedSurface("wall", 1.0f, 1.0f, "wall");
	m_basicMeshes->DrawPlaneMesh();
}

/***********************************************************
 *  RenderCuttingBoard()
 *
 *  A flat box with a light wood texture, on the left.
 ***********************************************************/
void SceneManager::RenderCuttingBoard()
{
	PlaceShape(glm::vec3(6.0f, 0.4f, 3.6f), glm::vec3(-4.6f, 0.2f, 1.0f));
	SetTexturedSurface("board", 1.0f, 1.0f, "wood");
	m_basicMeshes->DrawBoxMesh();
}

/***********************************************************
 *  RenderApple()
 *
 *  A sphere for the apple and a thin cylinder for the stem,
 *  resting on the cutting board.
 ***********************************************************/
void SceneManager::RenderApple()
{
	// red apple body (bottom touches the top of the board at y = 0.4)
	PlaceShape(glm::vec3(0.9f, 0.85f, 0.9f), glm::vec3(-5.2f, 1.25f, 1.0f));
	SetFlatSurface(0.75f, 0.10f, 0.10f, "fruit");
	m_basicMeshes->DrawSphereMesh();

	// brown stem on top of the apple
	PlaceShape(glm::vec3(0.06f, 0.35f, 0.06f), glm::vec3(-5.2f, 1.95f, 1.0f));
	SetFlatSurface(0.35f, 0.22f, 0.10f, "wood");
	m_basicMeshes->DrawCylinderMesh();
}

/***********************************************************
 *  RenderMug()
 *
 *  A blue mug made from three shapes: a cylinder body (open
 *  at the top), a torus handle and a flat cylinder disc for
 *  the coffee.
 ***********************************************************/
void SceneManager::RenderMug()
{
	// body (the top is not drawn so the mug is open)
	PlaceShape(glm::vec3(1.2f, 2.4f, 1.2f), glm::vec3(0.6f, 0.0f, 1.0f));
	SetTexturedSurface("mugBody", 2.0f, 1.0f, "ceramic");
	m_basicMeshes->DrawCylinderMesh(false, true, true);

	// handle: a torus standing upright on the right side; the inner
	// half is hidden inside the body
	PlaceShape(glm::vec3(0.8f, 0.8f, 0.8f), glm::vec3(1.8f, 1.2f, 1.0f));
	SetTexturedSurface("mugHandle", 1.0f, 1.0f, "ceramic");
	m_basicMeshes->DrawTorusMesh();

	// coffee: a flat disc just below the rim (only its top is drawn)
	PlaceShape(glm::vec3(1.12f, 1.0f, 1.12f), glm::vec3(0.6f, 1.16f, 1.0f));
	SetFlatSurface(0.25f, 0.14f, 0.08f, "coffee");
	m_basicMeshes->DrawCylinderMesh(true, false, false);
}

/***********************************************************
 *  RenderOilBottle()
 *
 *  A green oil bottle from four shapes: a cylinder body, a
 *  tapered cylinder shoulder, a thin cylinder neck and a dark
 *  cylinder cap.
 ***********************************************************/
void SceneManager::RenderOilBottle()
{
	// body
	PlaceShape(glm::vec3(0.75f, 3.0f, 0.75f), glm::vec3(4.0f, 0.0f, 0.8f));
	SetFlatSurface(0.55f, 0.75f, 0.15f, "glass");
	m_basicMeshes->DrawCylinderMesh();

	// shoulder: wide at the bottom (radius 0.75), narrow at the top (0.375)
	PlaceShape(glm::vec3(0.75f, 0.9f, 0.75f), glm::vec3(4.0f, 3.0f, 0.8f));
	m_basicMeshes->DrawTaperedCylinderMesh();

	// neck
	PlaceShape(glm::vec3(0.35f, 1.1f, 0.35f), glm::vec3(4.0f, 3.9f, 0.8f));
	m_basicMeshes->DrawCylinderMesh();

	// cap
	PlaceShape(glm::vec3(0.4f, 0.35f, 0.4f), glm::vec3(4.0f, 5.0f, 0.8f));
	SetFlatSurface(0.08f, 0.08f, 0.08f, "plastic");
	m_basicMeshes->DrawCylinderMesh();
}

/***********************************************************
 *  RenderSaltShaker()
 *
 *  A white salt shaker from two shapes: a tapered cylinder
 *  body and a sphere for the rounded top.
 ***********************************************************/
void SceneManager::RenderSaltShaker()
{
	// body: wide at the bottom, narrower at the top
	PlaceShape(glm::vec3(0.7f, 1.6f, 0.7f), glm::vec3(6.3f, 0.0f, 0.4f));
	SetFlatSurface(0.95f, 0.95f, 0.95f, "salt");
	m_basicMeshes->DrawTaperedCylinderMesh();

	// rounded top: the lower half of the sphere is hidden inside the body
	PlaceShape(glm::vec3(0.38f, 0.38f, 0.38f), glm::vec3(6.3f, 1.6f, 0.4f));
	m_basicMeshes->DrawSphereMesh();
}

/***********************************************************
 *  RenderScene()
 *
 *  Renders the 3D scene by drawing each object in turn.
 ***********************************************************/
void SceneManager::RenderScene()
{
	RenderTable();
	RenderWall();
	RenderCuttingBoard();
	RenderApple();
	RenderMug();
	RenderOilBottle();
	RenderSaltShaker();
}
