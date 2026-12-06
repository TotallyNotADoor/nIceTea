#include "nicetea.h"
#include "raylib.h"

namespace fs = filesystem;
constexpr unsigned int UINT_NAN = UINT_MAX;
constexpr float CHUNK_SIZE = 500.0f;

/******** JSON ********/
void from_json(const json &jsn, Rectangle &rect) {
	jsn.at("x").get_to(rect.x);
	jsn.at("y").get_to(rect.y);
	jsn.at("width").get_to(rect.width);
	jsn.at("height").get_to(rect.height);
}
void from_json(const json &jsn, LevelHitbox &level_hitbox) {
	jsn.at("hitbox").get_to(level_hitbox.Hitbox);
	jsn.at("active").get_to(level_hitbox.Active);
}
void from_json(const json &jsn, Trigger &trigger) {
	jsn.at("id").get_to(trigger.ID);
	jsn.at("hitbox").get_to(trigger.Hitbox);
	jsn.at("active").get_to(trigger.Active);
}
void from_json(const json &jsn, LevelProperties &level_properties) {
	jsn.at("size").get_to(level_properties.Size);
	jsn.at("x_chunks").get_to(level_properties.XChunks);
	jsn.at("y_chunks").get_to(level_properties.YChunks);
}

/******** Cache ********/
vector<vector<unsigned int>> GenerateLevelCache(unsigned short type) {
	Level.Properties.XChunks = static_cast<int>(Level.Properties.Size.width / CHUNK_SIZE) + 1;
	Level.Properties.YChunks = static_cast<int>(Level.Properties.Size.height / CHUNK_SIZE) + 1;

	const int total_chunks = Level.Properties.XChunks * Level.Properties.YChunks;
	vector<vector<unsigned int>> level_cache;
	level_cache.reserve(total_chunks);

	PhysicsObject chunk_checker;

	for (int y = 0; y < Level.Properties.YChunks; ++y) {
		for (int x = 0; x < Level.Properties.XChunks; ++x) {
			chunk_checker.Hitbox = {
				Level.Properties.Size.x + (x * CHUNK_SIZE),
				Level.Properties.Size.y + (y * CHUNK_SIZE),
				CHUNK_SIZE,
				CHUNK_SIZE
			};

			switch(type) {
				case 0:
					chunk_checker.IsCollidingWithLevel();
					break;
				case 1:
					chunk_checker.CheckTriggerCollisions();
					break;
				default:
					cerr << "ERROR: IDK what type of cache you want me to generate bro";
					break;
			}
			level_cache.push_back(chunk_checker.CurrentCollisionIDs);
		}
	}
	return level_cache;
}
vector<unsigned int> GetChunks(int chunk_x, int chunk_y) {
	vector<unsigned int> chunk_indices;
	for (int dy = 0; dy <= 1; ++dy) {
		for (int dx = 0; dx <= 1; ++dx) {
			int target_x = chunk_x + dx;
				int target_y = chunk_y + dy;
				unsigned int chunk_index = target_y * Level.Properties.XChunks + target_x;
				chunk_indices.push_back(chunk_index);
		}
	}
	return chunk_indices;
}
vector<unsigned int> GetChunksFromWorldCoordinates(float collider_x, float collider_y) {
	int x = static_cast<int>(floor((collider_x - Level.Properties.Size.x) / CHUNK_SIZE));
	int y = static_cast<int>(floor((collider_y - Level.Properties.Size.y) / CHUNK_SIZE));
	return GetChunks(x, y);
}

/******** Loaders ********/
LevelData LoadLevelData(const string &filename) {
	LevelData loaded_lvl;

	//From first file
	if (!fs::exists(Paths.at("levels") + filename + "_geometry" + Formats.at("level"))) {
		cerr << "ERROR: File " << filename << "_geometry" + Formats.at("level") << " does not exist" << '\n';
	}
	else {
		ifstream lvl_file(Paths.at("levels") + filename + "_geometry" + Formats.at("level"));
		if(!lvl_file.is_open()) {
			cerr << "ERROR: File exists, but could not open " << filename << "_geometry" << Formats.at("level") << '\n';
		}
		else {
			try {
				json parsed_json = json::parse(lvl_file);

				loaded_lvl.Properties = parsed_json["properties"].get<LevelProperties>();

				loaded_lvl.Geometry.clear();
				loaded_lvl.Geometry = parsed_json["geometry"].get<vector<LevelHitbox>>();

				loaded_lvl.Triggers.clear();
				loaded_lvl.Triggers = parsed_json["triggers"].get<vector<Trigger>>();
			}
			catch (const nlohmann::json::exception& error) {
				cerr << "JSON parsing error: " << error.what() << '\n';
			}
			lvl_file.close();
		}
	}

	//Cache file
	if (!fs::exists(Paths.at("levels") + filename + "_cache" + Formats.at("level"))) {
		cerr << "ERROR: File " << filename << "_cache" << Formats.at("level") << " does not exist" << '\n';

		/*vector<vector<unsigned int>> new_cache = GenerateLevelCache(0);
		json json_cache = new_cache;
		ofstream cache_file(Paths.at("levels") + filename + "_cache" + Formats.at("level"));
		cache_file << json_cache.dump();*/ //Fixpls

		cerr << "Cache not generated to " << filename << "_cache" + Formats.at("level") << '\n';
	}

	ifstream cache_file(Paths.at("levels") + filename + "_cache" + Formats.at("level"));
	if(!cache_file.is_open()) {
		cerr << "ERROR: Could not open " << filename << "_cache" << Formats.at("level") << '\n';
	}
	else {
		try {
			json parsed_json = json::parse(cache_file);
			loaded_lvl.GeometryCache = parsed_json["geometry"].get<vector<vector<unsigned int>>>();
			loaded_lvl.TriggersCache = parsed_json["triggers"].get<vector<vector<unsigned int>>>();
		}
		catch (const nlohmann::json::exception& error) {
			cerr << "JSON parsing error: " << error.what() << '\n';
		}
	}
	return loaded_lvl;
}

/******** Sprite ********/
Sprite::Sprite() {
	Texture = { 0, 0, 0, 0, 0 };
	TextureDimetions = {0.0f, 0.0f};
	TextureWasAllocatedHere = false;
	Rotation = 0.0f;
	Scale = {1.0f, 1.0f};
}
Sprite::Sprite(const string& path) {
	Texture = LoadTexture(path.c_str());
	TextureDimetions = {static_cast<float>(Texture.width), static_cast<float>(Texture.height)};
	TextureWasAllocatedHere = true;
	Rotation = 0.0f;
	Scale = {1.0f, 1.0f};
}
Sprite::Sprite(Image image) {
	Texture = (image.data != nullptr) ? LoadTextureFromImage(image) : Texture2D{ 0, 0, 0, 0, 0 };
	TextureDimetions = {static_cast<float>(Texture.width), static_cast<float>(Texture.height)};
	TextureWasAllocatedHere = true;
	Rotation = 0.0f;
	Scale = {1.0f, 1.0f};
}
Sprite::Sprite(Texture2D texture) {
	Texture = texture;
	TextureDimetions = {static_cast<float>(Texture.width), static_cast<float>(Texture.height)};
	TextureWasAllocatedHere = false;
	Rotation = 0.0f;
	Scale = {1.0f, 1.0f};
}
Sprite::Sprite(Sprite&& other) noexcept
	: Texture(other.Texture), TextureDimetions(other.TextureDimetions), TextureWasAllocatedHere(other.TextureWasAllocatedHere), Rotation(other.Rotation), Scale(other.Scale) {
	other.Texture = {0, 0, 0, 0, 0};
	other.TextureDimetions = {0.0f, 0.0f};
	other.Rotation = 0.0f;
	other.Scale = {1.0f, 1.0f};
}
Sprite& Sprite::operator=(Sprite&& other) noexcept {
	if (this != &other) {
		if (IsTextureValid(Texture) && TextureWasAllocatedHere) UnloadTexture(Texture);
		Texture = other.Texture;
		TextureWasAllocatedHere = other.TextureWasAllocatedHere;
		TextureDimetions = other.TextureDimetions;
		Rotation = other.Rotation;
		Scale = other.Scale;
		other.Texture = {0, 0, 0, 0, 0};
		other.TextureDimetions = {0.0f, 0.0f};
		other.TextureWasAllocatedHere = false;
		other.Rotation = 0.0f;
		other.Scale = {1.0f, 1.0f};
	}
	return *this;
}
void Sprite::DrawCentered(Rectangle source) const {
	float dest_width = fabs(source.width) * Scale.x;
	float dest_height = fabs(source.height) * Scale.y;

	DrawTexturePro(
		Texture,
		Rectangle{source.x, source.y, Flip.first ? -fabs(source.width) : fabs(source.width), Flip.second ? -fabs(source.height) : fabs(source.height)},
		Rectangle{Position.x, Position.y, dest_width, dest_height},
		Vector2{dest_width / 2.0f, dest_height / 2.0f},
		Rotation,
		Tint
	);
}

void Sprite::DrawCentered() const {
	DrawCentered(Rectangle{0.0f, 0.0f, (float)Texture.width, (float)Texture.height});
}
void Sprite::SetTexture(Texture2D texture) {
	if (Texture.id == texture.id) return;
	if (IsTextureValid(Texture)) UnloadTexture(Texture);
	Texture = texture;
	TextureWasAllocatedHere = false;
	TextureDimetions = {static_cast<float>(Texture.width), static_cast<float>(Texture.height)};
}
void Sprite::Draw() const {
	if (!IsTextureValid(Texture)) return;
	DrawCentered();
}
Sprite::~Sprite() {
	if(IsTextureValid(Texture) && TextureWasAllocatedHere) UnloadTexture(Texture);
}

/******** AtlasSprite ********/
AtlasSprite::AtlasSprite() : Sprite(), Frame(UINT_NAN), Frames(UINT_NAN) {}
AtlasSprite::AtlasSprite(const string& path, unsigned int frames) : Sprite(path), Frames(frames), Frame(0) {
	if(frames != UINT_NAN) AtlasPos.resize(frames);
}
AtlasSprite::AtlasSprite(Image image, unsigned int frames) : Sprite(image), Frames(frames), Frame(0) {
	if(frames != UINT_NAN) AtlasPos.resize(frames);
}
AtlasSprite::AtlasSprite(Texture2D texture, unsigned int frames) : Sprite(texture), Frames(frames), Frame(0) {
	if(frames != UINT_NAN) AtlasPos.resize(frames);
}
void AtlasSprite::SetFrame(unsigned int frame) {
	Frame = frame%Frames;
}
void AtlasSprite::ChangeFrame(unsigned int change) {
	Frame += change;
	Frame = Frame%Frames;
}
void AtlasSprite::Draw() const {
	if (!IsTextureValid(Texture) || Frame == UINT_NAN || Frame >= AtlasPos.size()) return;
	DrawCentered(AtlasPos[Frame]);
}

/******** AnimatedSprite ********/
AnimatedSprite::AnimatedSprite() : AtlasSprite(), Timer(0), FramesPerFrame(UINT_NAN) {}
AnimatedSprite::AnimatedSprite(const string& path, unsigned int frames, unsigned int fpf) : AtlasSprite(path, frames), FramesPerFrame(fpf), Timer(0) {}
AnimatedSprite::AnimatedSprite(Image image, unsigned int frames, unsigned int fpf) : AtlasSprite(image, frames), FramesPerFrame(fpf), Timer(0) {}
AnimatedSprite::AnimatedSprite(Texture2D texture, unsigned int frames, unsigned int fpf) : AtlasSprite(texture, frames), FramesPerFrame(fpf), Timer(0) {}
void AnimatedSprite::SetTimer(unsigned int timer) {
	Timer = timer%FramesPerFrame;
}
void AnimatedSprite::ChangeTimer(unsigned int change) {
	Timer += change;
	Timer = Timer%FramesPerFrame;
}
void AnimatedSprite::UpdateAnimation() {
	if(Frame == UINT_NAN || Frames == UINT_NAN || FramesPerFrame == UINT_NAN) return;
	Timer++;
	if(Timer >= FramesPerFrame) {
		Frame++;
		if(Frame >= Frames) Frame = 0;
		Timer = 0;
	}
}

/******** AnimatedSpriteEx ********/
AnimatedSpriteEx::AnimatedSpriteEx() : AnimatedSprite(), CurrentAnimation(0) {}
AnimatedSpriteEx::AnimatedSpriteEx(const string& path, unsigned int number_of_animations) : AnimatedSprite(path, UINT_NAN, UINT_NAN), CurrentAnimation(0) {
	AnimationSpan.resize(number_of_animations);
}
AnimatedSpriteEx::AnimatedSpriteEx(Image image, unsigned int number_of_animations) : AnimatedSprite(image, UINT_NAN, UINT_NAN), CurrentAnimation(0) {
	AnimationSpan.resize(number_of_animations);
}
AnimatedSpriteEx::AnimatedSpriteEx(Texture2D texture, unsigned int number_of_animations) : AnimatedSprite(texture, UINT_NAN, UINT_NAN), CurrentAnimation(0) {
	AnimationSpan.resize(number_of_animations);
}
void AnimatedSpriteEx::SetAnimation(unsigned int animation) {
	if(AnimationSpan.empty() || animation >= AnimationSpan.size()) return;
	CurrentAnimation = animation;
	Frame = 0;
	Frames = (AnimationSpan[animation].EndPos - AnimationSpan[animation].StartPos) + 1;
	FramesPerFrame = AnimationSpan[animation].OneFrameLength;
	Timer = 0;
}
void AnimatedSpriteEx::ChangeAnimation(unsigned int change) {
	if(AnimationSpan.empty() || change >= AnimationSpan.size()) return;
	unsigned int animation = CurrentAnimation + change;
	animation = animation%AnimationSpan.size();
	SetAnimation(animation);
}
void AnimatedSpriteEx::Draw() const {
	if (!IsTextureValid(Texture) || Frame == UINT_NAN || AnimationSpan.empty() || CurrentAnimation >= AnimationSpan.size()) return;
	unsigned int atlasIndex = Frame + AnimationSpan[CurrentAnimation].StartPos;
	if (atlasIndex >= AtlasPos.size()) return;

	DrawCentered(AtlasPos[atlasIndex]);
}

/******** PhysicsObject ********/
PhysicsObject::PhysicsObject() {
	Velocity = {0.0f, 0.0f};
	MaxVelocity = {10.0f, 10.0f};
	Friction = 0.5f;
	CurrentCollisionIDs = {};
}
PhysicsObject::PhysicsObject(float gravity_strength, float friction) {
	Velocity = {0.0f, 0.0f};
	MaxVelocity = {10.0f, 10.0f};
	Friction = friction;
	CurrentCollisionIDs = {};
}
PhysicsObject::PhysicsObject(float gravity_strength, float friction, Vector2 max_velocity) {
	Velocity = {0.0f, 0.0f};
	MaxVelocity = max_velocity;
	Friction = friction;
	CurrentCollisionIDs = {};
}
void PhysicsObject::ApplyFriction(bool affect_y) {
	if(affect_y) Velocity = Vector2Scale(Velocity, Friction);
	else Velocity.x = Velocity.x * Friction;
}
void PhysicsObject::ApplyForce(Vector2 force) {
	Velocity = Vector2Add(Velocity, force);
	Velocity = Vector2Clamp(Velocity, Vector2Negate(MaxVelocity), MaxVelocity);
}
bool PhysicsObject::IsCollidingWithLevel() {
	CurrentCollisionIDs.clear();
	for(size_t i = 0; i < Level.Geometry.size(); ++i) {
		if(Level.Geometry[i].Active && CheckCollisionRecs(Hitbox, Level.Geometry[i].Hitbox)) {
			CurrentCollisionIDs.push_back(static_cast<unsigned int>(i));
		}
	}
	return !CurrentCollisionIDs.empty();
}
bool PhysicsObject::IsCollidingWithLevelChunks() {
	vector<unsigned int> chunk_colliders = CurrentCollisionIDs;
	CurrentCollisionIDs.clear();
	for(unsigned int chunk_idx : chunk_colliders) {
		if (chunk_idx < Level.GeometryCache.size()) {
				for(unsigned int collider : Level.GeometryCache[chunk_idx]) {
					if(collider < Level.Geometry.size() && Level.Geometry[collider].Active && CheckCollisionRecs(Hitbox, Level.Geometry[collider].Hitbox)) {
						CurrentCollisionIDs.push_back(collider);
					}
				}
		}
	}
	sort(CurrentCollisionIDs.begin(), CurrentCollisionIDs.end());
	CurrentCollisionIDs.erase(unique(CurrentCollisionIDs.begin(), CurrentCollisionIDs.end()), CurrentCollisionIDs.end());
	return !CurrentCollisionIDs.empty();
}
bool PhysicsObject::IsCollidingWithCurrentCollider() {
	for(unsigned int i : CurrentCollisionIDs) {
		if(i < Level.Geometry.size() && CheckCollisionRecs(Level.Geometry[i].Hitbox, Hitbox)) {
			return true;
		}
	}
	return false;
}
void PhysicsObject::CheckTriggerCollisions() {
	CurrentTriggerCollisions.clear();
	for(Trigger i : Level.Triggers) {
		if(i.Active && CheckCollisionRecs(Hitbox, i.Hitbox)) CurrentTriggerCollisions.push_back(i.ID);
	}
}
void PhysicsObject::MoveAndCollide() {
	TouchingWall = false;
	Position.x += Velocity.x;
	Hitbox.x = Position.x;
	CurrentCollisionIDs = GetChunksFromWorldCoordinates(Position.x, Position.y);
	if(IsCollidingWithLevelChunks()) {
		short direction = Sign(Velocity.x);
		if(direction != 0) {
			while(IsCollidingWithCurrentCollider()) {
				Position.x -= direction;
				Hitbox.x = Position.x;
			}
		}
		Position.x = round(Position.x);
		Hitbox.x = Position.x;

		Hitbox.x += direction;
		if(IsCollidingWithCurrentCollider()) TouchingWall = true;
		Hitbox.x -= direction;

		Velocity.x = 0.0f;
		CurrentCollisionIDs.clear();
	}

	Grounded = false;
	Position.y += Velocity.y;
	Hitbox.y = Position.y;
	CurrentCollisionIDs = GetChunksFromWorldCoordinates(Position.x, Position.y);
	if(IsCollidingWithLevelChunks()) {
		short direction = Sign(Velocity.y);
		if(direction != 0) {
			while(IsCollidingWithCurrentCollider()) {
				Position.y -= direction;
				Hitbox.y = Position.y;
			}
		}
		Position.y = round(Position.y);
		Hitbox.y = Position.y;

		Hitbox.y += 1.0f;
		if(IsCollidingWithCurrentCollider()) Grounded = true;
		Hitbox.y -= 1.0f;

		Velocity.y = 0.0f;
		CurrentCollisionIDs.clear();
	}
}

/******** PhysicsEntity ********/
PhysicsEntity::PhysicsEntity(float gravity_strength, float friction, Vector2 max_velocity, const string& path, unsigned int number_of_animations)
	: PhysicsObject(gravity_strength, friction, max_velocity), AnimatedSpriteEx(path, number_of_animations) {}

PhysicsEntity::PhysicsEntity(float gravity_strength, float friction, Vector2 max_velocity, Image image, unsigned int number_of_animations)
	: PhysicsObject(gravity_strength, friction, max_velocity), AnimatedSpriteEx(image, number_of_animations) {}

PhysicsEntity::PhysicsEntity(float gravity_strength, float friction, Vector2 max_velocity, Texture2D texture, unsigned int number_of_animations)
	: PhysicsObject(gravity_strength, friction, max_velocity), AnimatedSpriteEx(texture, number_of_animations) {}

/******** Standalone Functions ********/
bool IsRectVisibleOnScreen(Rectangle rect, Camera2D camera) {
	Vector2 topLeft = GetScreenToWorld2D((Vector2){ 0, 0 }, camera);
	Vector2 bottomRight = GetScreenToWorld2D(
		(Vector2){ (float)GetScreenWidth(), (float)GetScreenHeight() },
		camera
	);

	Rectangle view = {
		topLeft.x,
		topLeft.y,
		bottomRight.x - topLeft.x,
		bottomRight.y - topLeft.y
	};

	return CheckCollisionRecs(rect, view);
}
