#pragma once
#include <raylib.h>
#include <raymath.h>
#include <vector>
#include <memory>
#include <string>
#include <cmath>
#include <climits>
#include <iostream>
#include <fstream>
#include <algorithm>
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
	{"RIGHT", KEY_RIGHT}
};

const unordered_map<string, string> Paths = {
	{"levels", "res/levels/"},
	{"graphics", "res/graphics/"}
};

/******** Structs ********/
struct LevelHitbox {
	Rectangle Hitbox;
	bool Active;
};

struct Trigger : LevelHitbox {
	unsigned int ID;
	Rectangle Hitbox;
	bool Active;
};

struct LevelProperties {
	Rectangle Size;
	unsigned int XChunks;
	unsigned int YChunks;
};

struct LevelSprite;

struct LevelData {
	LevelProperties Properties;
	vector<Trigger> Triggers;
	vector<LevelHitbox> Geometry;
	unique_ptr<vector<LevelSprite>> Visuals;
	vector<vector<unsigned int>> GeometryCache;
	vector<vector<unsigned int>> TriggersCache;
	vector<vector<unsigned int>> VisualsCache;
};

inline LevelData Level;

/******* JSON ********/
void from_json(const json& jsn, Rectangle& rect);
void from_json(const json& jsn, LevelHitbox& level_hitbox);
void from_json(const json& jsn, Trigger& trigger);
void from_json(const json& jsn, LevelProperties& level_properties);

/******* Level ********/
void LoadLevel(const string &path, LevelProperties &properties, vector<LevelHitbox> &geometry, vector<Trigger> &triggers);
vector<vector<unsigned int>> LoadCache(const string &path);

/******** Cache ********/
bool IsRectVisibleOnScreen(Rectangle rect, Camera2D camera);

vector<vector<unsigned int>> GenerateLevelCache(unsigned short type);
vector<unsigned int> GetChunksFromWorldCoordinates(float collider_x, float collider_y);

/******** Math ********/
template<typename Type>
short Sign(Type val) noexcept {
	return (Type(0) < val) - (val < Type(0));
}

/******* Classes ********/
class GameObject {
	public:
		Vector2 Position;

		GameObject();
};

class Sprite : public virtual GameObject {
	protected:
		Texture2D Texture;
		bool TextureWasAllocatedHere;
	public:
		Vector2 TextureDimetions;

		explicit Sprite();
		explicit Sprite(const string& path);
		explicit Sprite(Image image);
		explicit Sprite(Texture2D texture);

		Sprite(Sprite&& other) noexcept;
		Sprite& operator=(Sprite&& other) noexcept;

		Sprite(const Sprite&) = delete;
		Sprite& operator=(const Sprite&) = delete;

		void SetTexture(Texture2D texture);
		virtual void Draw() const;

		virtual ~Sprite();
		unsigned int Frame;
};

class AtlasSprite : public Sprite {
	protected:
		unsigned int Frame;
		unsigned int Frames;
	public:
		vector<Rectangle> AtlasPos;

		AtlasSprite();
		AtlasSprite(const string& path, unsigned int frames);
		AtlasSprite(Image image, unsigned int frames);
		AtlasSprite(Texture2D texture, unsigned int frames);

		void SetFrame(unsigned int frame);
		void ChangeFrame(unsigned int change);

		virtual void Draw() const override;
};

struct LevelSprite {
	AtlasSprite Visual;
	bool Active;

	explicit LevelSprite(Texture2D texture, unsigned int available_frames)
			: Visual(texture, available_frames), Active(true) {};
};

class AnimatedSprite : public AtlasSprite {
	protected:
		unsigned int Timer;
	public:
		unsigned int FramesPerFrame;

		AnimatedSprite();
		AnimatedSprite(const string& path, unsigned int frames, unsigned int fpf);
		AnimatedSprite(Image image, unsigned int frames, unsigned int fpf);
		AnimatedSprite(Texture2D texture, unsigned int frames, unsigned int fpf);

		void SetTimer(unsigned int timer);
		void ChangeTimer(unsigned int change);
		void UpdateAnimation();
};

class AnimatedSpriteEx : public AnimatedSprite {
	protected:
		struct AnimationData {
			unsigned int StartPos;
			unsigned int EndPos;
			unsigned int OneFrameLength;
		};
		unsigned int CurrentAnimation;
	public:
		vector<AnimationData> AnimationSpan;
		AnimatedSpriteEx();
		AnimatedSpriteEx(const string& path, unsigned int number_of_animations);
		AnimatedSpriteEx(Image image, unsigned int number_of_animations);
		AnimatedSpriteEx(Texture2D texture, unsigned int number_of_animations);

		void SetAnimation(unsigned int animation);
		void ChangeAnimation(unsigned int change);

		void Draw() const override;
};

class PhysicsObject : public virtual GameObject {
	protected:
		bool IsCollidingWithCurrentCollider();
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
		PhysicsObject(float gravity_strength, float friction);
		PhysicsObject(float gravity_strength, float friction, Vector2 max_velocity);

		void ApplyFriction(bool affect_y);
		void ApplyForce(Vector2 force);

		void CheckTriggerCollisions();
		bool IsCollidingWithLevel();
		bool IsCollidingWithLevelChunks();
		void MoveAndCollide();
};

/******** Remove in "finished" framework since this is just for jame gam */
class PhysicsEntity : public PhysicsObject, public AnimatedSpriteEx {
	public:
		PhysicsEntity(float gravity_strength, float friction, Vector2 max_velocity, const string& path, unsigned int number_of_animations);
		PhysicsEntity(float gravity_strength, float friction, Vector2 max_velocity, Image image, unsigned int number_of_animations);
		PhysicsEntity(float gravity_strength, float friction, Vector2 max_velocity, Texture2D texture, unsigned int number_of_animations);
};
