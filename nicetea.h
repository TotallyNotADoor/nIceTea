#pragma once
#include <raylib.h>
#include <raymath.h>
#include <cmath>
#include <vector>
#include <memory>
#include <string>
#include <sstream>
#include <utility>
#include <fstream>
#include <climits>
#include <iostream>
#include <algorithm>
#include <functional>
#include <filesystem>
#include <unordered_map>
#include <nlohmann/json.hpp>

using json = nlohmann::json;
using namespace std;

/******** Utils ********/
inline unordered_map<string, unsigned int> Keybinds = {
	{"UP", KEY_W},
	{"DOWN", KEY_S},
	{"LEFT", KEY_LEFT},
	{"RIGHT", KEY_RIGHT}};

const unordered_map<string, string> Paths = {
	{"levels", "res/levels/"},
	{"visuals", "res/visuals/"}};

const unordered_map<string, string> Formats = {
	{"levels", ".json"},
	{"visuals", ".png"}};

/******** Structs ********/
struct LevelProperties
{
	Rectangle Size;
	unsigned int XChunks;
	unsigned int YChunks;
};

struct LevelHitbox
{
	Rectangle Hitbox;
	bool Active;
};

struct Trigger : LevelHitbox
{
	unsigned int ID;
};

struct LevelSpriteImport {
	Vector2 position;
	Rectangle atlas_pos;
	float rotation;
	Vector2 scale;
	unsigned int texture_id;
	bool active;
};

/******* JSON ********/
void from_json(const json &jsn, Rectangle &rect);
void from_json(const json &jsn, Vector2 &vect2);
void from_json(const json &jsn, LevelHitbox &level_hitbox);
void from_json(const json &jsn, Trigger &trigger);
void from_json(const json &jsn, LevelProperties &level_properties);
void from_json(const json &jsn, LevelSpriteImport &level_sprite_import);

/******** Cache ********/
bool IsRectVisibleOnScreen(const Rectangle rect, const Rectangle view);
bool IsRectVisibleOnScreen(const Rectangle rect, const Camera2D &camera);

vector<vector<unsigned int>> GenerateLevelCache(vector<Rectangle> &to_cache, LevelProperties &level_properties);
vector<unsigned int> GetChunksFromWorldCoordinates(float collider_x, float collider_y);

/******** Math ********/
template <typename Type>
short Sign(Type val) noexcept
{
	return (Type(0) < val) - (val < Type(0));
}

/******* Classes ********/
class GameObject
{
public:
	Vector2 Position{0.0f, 0.0f};

	GameObject() = default;
	virtual ~GameObject() = default;
};
class Sprite : public virtual GameObject
{
protected:
	Texture2D Texture;
	bool TextureWasAllocatedHere;

	void DrawCentered(Rectangle source, const Camera2D &camera) const;
	void DrawCentered(const Camera2D &camera) const;

public:
	Vector2 TextureDimetions;
	Vector2 Scale;
	Color Tint;
	pair<bool, bool> Flip;
	float Rotation;

	explicit Sprite();
	explicit Sprite(const string &path);
	explicit Sprite(Image image);
	explicit Sprite(Texture2D texture);

	Sprite(Sprite &&other) noexcept;
	Sprite &operator=(Sprite &&other) noexcept;

	Sprite(const Sprite &) = delete;
	Sprite &operator=(const Sprite &) = delete;

	void SetTexture(Texture2D texture);

	virtual Rectangle GetBounds() const;
	virtual void Draw(const Camera2D &camera) const;

	virtual ~Sprite();
};

class AtlasSprite : public Sprite
{
protected:
	unsigned int Frame;
	unsigned int Frames;
public:
	virtual Rectangle GetBounds() const override ;

	vector<Rectangle> AtlasPos;

	AtlasSprite();
	AtlasSprite(const string &path, unsigned int frames);
	AtlasSprite(Image image, unsigned int frames);
	AtlasSprite(Texture2D texture, unsigned int frames);

	AtlasSprite(AtlasSprite &&) noexcept = default;
	AtlasSprite &operator=(AtlasSprite &&) noexcept = default;

	void SetFrame(unsigned int frame);
	void ChangeFrame(short int change);

	virtual void Draw(const Camera2D &camera) const override;
};

struct LevelSprite : public AtlasSprite{
	bool Active;

	explicit LevelSprite(Texture2D texture, unsigned int available_frames, bool active);
	LevelSprite(LevelSprite &&) noexcept = default;
	LevelSprite &operator=(LevelSprite &&) noexcept = default;
};

/******* Level ********/	//Srry for random but it has to be here 😭
class LevelObject : public virtual GameObject {
public:
	enum class ObjectType : unsigned int {
		ANCHOR = 0,
		SIGN = 1,
	};

	ObjectType Type;

	explicit LevelObject(ObjectType type = ObjectType::ANCHOR) : Type(type) {}
	virtual ~LevelObject() = default;

	virtual void Update() {}
	virtual void Draw(const Camera2D &camera) const {}
};
struct LevelData
{
	LevelProperties Properties;
	vector<LevelHitbox> Geometry;
	vector<Trigger> Triggers;
	vector<LevelSprite> Visuals;
	vector<unique_ptr<LevelObject>> Objects;
	vector<Texture2D> Textures;
	vector<vector<unsigned int>> GeometryCache;
	vector<vector<unsigned int>> TriggersCache;
	vector<vector<unsigned int>> VisualsCache;
};

inline LevelData Level;
inline Camera2D TheCamera;

LevelData LoadLevelData(const string &filename);
void DrawLevelVisuals(Camera2D camera);

/******** More Classes ********/
class AnimatedSprite : public AtlasSprite
{
protected:
	unsigned int Timer;

public:
	unsigned int FramesPerFrame;

	AnimatedSprite();
	AnimatedSprite(const string &path, unsigned int frames, unsigned int fpf);
	AnimatedSprite(Image image, unsigned int frames, unsigned int fpf);
	AnimatedSprite(Texture2D texture, unsigned int frames, unsigned int fpf);

	void SetTimer(unsigned int timer);
	void ChangeTimer(short change);
	void UpdateAnimation();
};

class AnimatedSpriteEx : public AnimatedSprite
{
protected:
	struct AnimationData
	{
		int StartPos;
		int EndPos;
		unsigned int OneFrameLength;
	};
	unsigned int CurrentAnimation;

public:
	vector<AnimationData> AnimationSpan;
	AnimatedSpriteEx();
	AnimatedSpriteEx(const string &path, unsigned int number_of_animations);
	AnimatedSpriteEx(Image image, unsigned int number_of_animations);
	AnimatedSpriteEx(Texture2D texture, unsigned int number_of_animations);

	void SetAnimation(unsigned int animation);
	void ChangeAnimation(short int change);

	void Draw(const Camera2D &camera) const override;
};

class PhysicsObject : public virtual GameObject
{
protected:
	bool IsCollidingWithCurrentColliders();
public:
	Rectangle Hitbox;
	Vector2 Velocity;
	Vector2 MaxVelocity;
	float Friction;
	vector<unsigned int> CurrentTriggerCollisions;
	vector<unsigned int> CurrentCollisionIDs;
	bool TouchingWall;
	bool Grounded;
	PhysicsObject();
	PhysicsObject(float friction);
	PhysicsObject(float friction, Vector2 max_velocity);

	void ApplyFriction(bool affect_y);
	void ApplyForce(Vector2 force);

	void CheckTriggerCollisions(vector<unsigned int>& level_chunks);
	bool IsCollidingWithLevel(vector<unsigned int>& level_chunks);

	void ExecuteTriggerCode();

	void MoveAndCollide();
};

/******** Remove in "finished" framework since this is just for jame gam */
class PhysicsEntity : public PhysicsObject, public AnimatedSpriteEx
{
public:
	PhysicsEntity(float friction, Vector2 max_velocity, const string &path, unsigned int number_of_animations);
	PhysicsEntity(float friction, Vector2 max_velocity, Image image, unsigned int number_of_animations);
	PhysicsEntity(float friction, Vector2 max_velocity, Texture2D texture, unsigned int number_of_animations);
};

void ExecuteObjectcode();
void DrawObjects(const Camera2D &camera);
