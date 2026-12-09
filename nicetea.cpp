#include "nicetea.h"
#include <filesystem>

namespace fs = filesystem;

constexpr unsigned int UINT_NAN = UINT_MAX;
constexpr float CHUNK_SIZE = 500.0f;

/******** JSON ********/
void from_json(const json &jsn, Rectangle &rect)
{
	jsn.at("x").get_to(rect.x);
	jsn.at("y").get_to(rect.y);
	jsn.at("width").get_to(rect.width);
	jsn.at("height").get_to(rect.height);
}
void from_json(const json &jsn, Vector2 &vect2)
{
	jsn.at("x").get_to(vect2.x);
	jsn.at("y").get_to(vect2.y);
}
void from_json(const json &jsn, LevelHitbox &level_hitbox)
{
	jsn.at("hitbox").get_to(level_hitbox.Hitbox);
	jsn.at("active").get_to(level_hitbox.Active);
}
void from_json(const json &jsn, Trigger &trigger)
{
	jsn.at("id").get_to(trigger.ID);
	jsn.at("hitbox").get_to(trigger.Hitbox);
	jsn.at("active").get_to(trigger.Active);
}
void from_json(const json &jsn, LevelProperties &level_properties)
{
	jsn.at("size").get_to(level_properties.Size);
	jsn.at("x_chunks").get_to(level_properties.XChunks);
	jsn.at("y_chunks").get_to(level_properties.YChunks);
}
void from_json(const json &jsn, LevelSpriteImport &level_sprite_import)
{
	jsn.at("position").get_to(level_sprite_import.position);
	jsn.at("texture_id").get_to(level_sprite_import.texture_id);
	jsn.at("hitbox").get_to(level_sprite_import.atlas_pos);
	jsn.at("rotation").get_to(level_sprite_import.rotation);
	jsn.at("scale").get_to(level_sprite_import.scale);
	jsn.at("active").get_to(level_sprite_import.active);
}

/******** Cache ********/
vector<vector<unsigned int>> GenerateLevelCache(vector<Rectangle> &to_cache, LevelProperties &level_properties)
{
	level_properties.XChunks = static_cast<int>(level_properties.Size.width / CHUNK_SIZE) + 1;
	level_properties.YChunks = static_cast<int>(level_properties.Size.height / CHUNK_SIZE) + 1;

	const int total_chunks = level_properties.XChunks * level_properties.YChunks;
	vector<vector<unsigned int>> level_cache;
	level_cache.reserve(total_chunks);
	unsigned int size = to_cache.size();
	vector<unsigned int> temp_cache;

	for (int y = 0; y < level_properties.YChunks; ++y)
	{
		for (int x = 0; x < level_properties.XChunks; ++x)
		{
			temp_cache.clear();
			Rectangle hitbox = {
				level_properties.Size.x + (x * CHUNK_SIZE),
				level_properties.Size.y + (y * CHUNK_SIZE),
				CHUNK_SIZE,
				CHUNK_SIZE};

				for(unsigned int i = 0; i<size; ++i) {
					if(CheckCollisionRecs(hitbox, to_cache[i])) temp_cache.push_back(i);
				};

			level_cache.push_back(temp_cache);
		}
	}
	return level_cache;
}
vector<unsigned int> GetChunks(int chunk_x, int chunk_y)
{
	vector<unsigned int> chunk_indices;
	for (int dy = 0; dy <= 1; ++dy)
	{
		for (int dx = 0; dx <= 1; ++dx)
		{
			int target_x = chunk_x + dx;
			int target_y = chunk_y + dy;
			unsigned int chunk_index = target_y * Level.Properties.XChunks + target_x;
			chunk_indices.push_back(chunk_index);
		}
	}
	return chunk_indices;
}
vector<unsigned int> GetChunksFromWorldCoordinates(float collider_x, float collider_y)
{
	int x = static_cast<int>(floor((collider_x - Level.Properties.Size.x) / CHUNK_SIZE));
	int y = static_cast<int>(floor((collider_y - Level.Properties.Size.y) / CHUNK_SIZE));
	return GetChunks(x, y);
}

/******** Loaders ********/
LevelData LoadLevelData(const string &filename)
{
	LevelData loaded_lvl;
	bool is_properly_loaded = true;
	string raw_level_content;
	size_t current_hash = 0;

	//Visuals
	if (!fs::exists(Paths.at("levels") + filename + "_visuals" + Formats.at("levels"))) {
		cerr << "ERROR: File " << filename << "_visuals" << Formats.at("levels") << " does not exist" << '\n';
		is_properly_loaded = false;
	}
	else {
		ifstream visuals_file(Paths.at("levels") + filename + "_visuals" + Formats.at("levels"));
		if (!visuals_file.is_open())
		{
			cerr << "ERROR: Could not open " << filename << "_visuals" << Formats.at("levels") << '\n';
			is_properly_loaded = false;
		}
		else
		{
			try
			{
				json parsed_json = json::parse(visuals_file);

				loaded_lvl.Visuals.clear();
				loaded_lvl.Visuals.reserve(parsed_json["sprites"].size());

				for (const auto &obj_json : parsed_json["textures"])
					{
						string fname = obj_json.get<string>();
						loaded_lvl.Textures.push_back(LoadTexture((Paths.at("visuals") + fname + Formats.at("visuals")).c_str()));
					}

				for (const LevelSpriteImport &obj_json : parsed_json["sprites"]) {
					const Vector2 position = obj_json.position;
					const Rectangle atlas_pos = obj_json.atlas_pos;
					const float rotation = obj_json.rotation;
					const Vector2 scale = obj_json.scale;
					const unsigned int texture_id = obj_json.texture_id;
					const bool active = obj_json.active;

					loaded_lvl.Visuals.emplace_back(loaded_lvl.Textures[texture_id], 1, active);
					loaded_lvl.Visuals.back().AtlasPos[0] = atlas_pos;
					loaded_lvl.Visuals.back().Position = position;
					loaded_lvl.Visuals.back().Rotation = rotation;
					loaded_lvl.Visuals.back().Scale = scale;
				}
			}
			catch (const nlohmann::json::exception &error)
			{
				cerr << "JSON parsing error: " << error.what() << '\n';
				is_properly_loaded = false;
			}
		}
	}

	if (!is_properly_loaded) return {};

	//Most otehr data
	if (!fs::exists(Paths.at("levels") + filename + "_geometry" + Formats.at("levels")))
	{
		cerr << "ERROR: File " << filename << "_geometry" + Formats.at("levels") << " does not exist" << '\n';
		is_properly_loaded = false;
	}
	else
	{
		ifstream lvl_file(Paths.at("levels") + filename + "_geometry" + Formats.at("levels"));
		if (!lvl_file.is_open())
		{
			cerr << "ERROR: File exists, but could not open " << filename << "_geometry" << Formats.at("levels") << '\n';
			is_properly_loaded = false;
		}
		else
		{
			try
			{
				stringstream buffer;
				buffer << lvl_file.rdbuf();
				raw_level_content = buffer.str();

				current_hash = std::hash<std::string>{}(raw_level_content);

				json parsed_json = json::parse(raw_level_content);

				loaded_lvl.Properties = parsed_json["properties"].get<LevelProperties>();

				loaded_lvl.Geometry.clear();
				loaded_lvl.Geometry = parsed_json["geometry"].get<vector<LevelHitbox>>();

				loaded_lvl.Triggers.clear();
				loaded_lvl.Triggers = parsed_json["triggers"].get<vector<Trigger>>();

				// Fucking objects
				for (const auto &obj_json : parsed_json["objects"])
				{
					auto type = static_cast<LevelObject::ObjectType>(obj_json.value("type", 0u));
					switch (type)
					{
					case LevelObject::ObjectType::ANCHOR: {
						//anchor loader
						break;
					}
					case LevelObject::ObjectType::SIGN: {
						//sign loader
						break;
					}
					default:
						cerr << "WARNING: Unknown object type: " << static_cast<unsigned int>(type) << '\n';
						break;
					}
				}
			}
			catch (const nlohmann::json::exception &error)
			{
				cerr << "JSON parsing error: " << error.what() << '\n';
				is_properly_loaded = false;
			}
			lvl_file.close();
		}
	}

	//Cache
	bool is_cached = true;
	if (!fs::exists(Paths.at("levels") + filename + "_cache" + Formats.at("levels")))
	{
		cerr << "ERROR: File " << filename << "_cache" << Formats.at("levels") << " does not exist" << '\n';
		is_cached = false;
	}
	else
	{
		ifstream cache_file(Paths.at("levels") + filename + "_cache" + Formats.at("levels"));
		if (!cache_file.is_open())
		{
			cerr << "ERROR: Could not open " << filename << "_cache" << Formats.at("levels") << '\n';
			is_cached = false;
		}
		else
		{
			try
			{
				json parsed_json = json::parse(cache_file);

				size_t saved_hash = parsed_json.value("hash", size_t{0});

				if (saved_hash != current_hash)
				{
						is_cached = false; // Geometry changed, rebuild cache
				}
				else
				{
					loaded_lvl.GeometryCache = parsed_json["geometry"].get<vector<vector<unsigned int>>>();
					loaded_lvl.TriggersCache = parsed_json["triggers"].get<vector<vector<unsigned int>>>();
					loaded_lvl.VisualsCache = parsed_json["visuals"].get<vector<vector<unsigned int>>>();
				}
			}
			catch (const nlohmann::json::exception &error)
			{
				cerr << "JSON parsing error: " << error.what() << '\n';
				is_cached = false;
			}
		}
	}

	//Bad level file handling
	if(is_properly_loaded && is_cached) return loaded_lvl;
	else if (is_properly_loaded && !is_cached) {
		cerr << "Cache in " << Paths.at("visuals") << filename << Formats.at("visuals") << " is invalid - overwriting with new cache" << '\n';
		vector<Rectangle> to_cache_geometry;
		vector<Rectangle> to_cache_triggers;
		vector<Rectangle> to_cache_visuals;
		for(auto i : loaded_lvl.Geometry) {
			to_cache_geometry.push_back(i.Hitbox);
		}
		for(auto i : loaded_lvl.Triggers) {
			to_cache_triggers.push_back(i.Hitbox);
		}
		for(const auto &sprite : loaded_lvl.Visuals) {
			to_cache_visuals.push_back(sprite.GetBounds());
		}
		loaded_lvl.GeometryCache = GenerateLevelCache(to_cache_geometry, loaded_lvl.Properties);
		loaded_lvl.TriggersCache = GenerateLevelCache(to_cache_triggers, loaded_lvl.Properties);
		loaded_lvl.VisualsCache = GenerateLevelCache(to_cache_visuals, loaded_lvl.Properties);

		to_cache_geometry.clear();
		to_cache_triggers.clear();

		json generated_cache = {
			{"hash", current_hash},
			{"geometry", loaded_lvl.GeometryCache},
			{"triggers", loaded_lvl.TriggersCache},
			{"visuals", loaded_lvl.VisualsCache}
		};

		ofstream cache_output(Paths.at("levels") + filename + "_cache" + Formats.at("levels"));
		cache_output << generated_cache.dump();

		return loaded_lvl;
	}
	else return {};
}
/******** Level ********/
void DrawLevelVisuals(Camera2D camera)
{
	if (Level.Visuals.empty() || Level.VisualsCache.empty()) return;

	Vector2 topLeft = GetScreenToWorld2D({0.0f, 0.0f}, camera);
	Vector2 bottomRight = GetScreenToWorld2D(
		{static_cast<float>(GetScreenWidth()), static_cast<float>(GetScreenHeight())},
		camera);

	Rectangle view = {
		topLeft.x,
		topLeft.y,
		bottomRight.x - topLeft.x,
		bottomRight.y - topLeft.y
	};

	int min_x = max(0, static_cast<int>(floor((view.x - Level.Properties.Size.x) / CHUNK_SIZE)));
	int max_x = min(static_cast<int>(Level.Properties.XChunks) - 1,
					static_cast<int>(floor((view.x + view.width - Level.Properties.Size.x) / CHUNK_SIZE)));

	int min_y = max(0, static_cast<int>(floor((view.y - Level.Properties.Size.y) / CHUNK_SIZE)));
	int max_y = min(static_cast<int>(Level.Properties.YChunks) - 1,
					static_cast<int>(floor((view.y + view.height - Level.Properties.Size.y) / CHUNK_SIZE)));

	static vector<unsigned int> seen_stamp;
	static unsigned int current_stamp = 1;

	if (seen_stamp.size() < Level.Visuals.size())
		{
			seen_stamp.resize(Level.Visuals.size(), 0);
		}
	if (current_stamp == UINT_MAX)
		{
			fill(seen_stamp.begin(), seen_stamp.end(), 0);
			current_stamp = 1;
		}
	else
		{
			++current_stamp;
		}

	const size_t visual_count = Level.Visuals.size();

	for (int y = min_y; y <= max_y; ++y)
	{
		for (int x = min_x; x <= max_x; ++x)
		{
			unsigned int chunk_ids = static_cast<unsigned int>(y) * Level.Properties.XChunks + static_cast<unsigned int>(x);
			if (chunk_ids < Level.VisualsCache.size())
			{
				for (unsigned int ids : Level.VisualsCache[chunk_ids])
				{
					if (ids < visual_count && seen_stamp[ids] != current_stamp)
					{
						seen_stamp[ids] = current_stamp;

						const LevelSprite &sprite = Level.Visuals[ids];
						if (sprite.Active && CheckCollisionRecs(sprite.GetBounds(), view))
						{
							sprite.Draw(camera);
						}
					}
				}
			}
		}
	}
}


/******** Sprite ********/
Sprite::Sprite()
{
	Texture = {0, 0, 0, 0, 0};
	TextureDimetions = {0.0f, 0.0f};
	TextureWasAllocatedHere = false;
	Rotation = 0.0f;
	Scale = {1.0f, 1.0f};
	Tint = WHITE;
	Flip = {false, false};
}
Sprite::Sprite(const string &path)
{
	Texture = LoadTexture(path.c_str());
	TextureDimetions = {static_cast<float>(Texture.width), static_cast<float>(Texture.height)};
	TextureWasAllocatedHere = true;
	Rotation = 0.0f;
	Scale = {1.0f, 1.0f};
	Tint = WHITE;
	Flip = {false, false};
}
Sprite::Sprite(Image image)
{
	Texture = (image.data != nullptr) ? LoadTextureFromImage(image) : Texture2D{0, 0, 0, 0, 0};
	TextureDimetions = {static_cast<float>(Texture.width), static_cast<float>(Texture.height)};
	TextureWasAllocatedHere = true;
	Rotation = 0.0f;
	Scale = {1.0f, 1.0f};
	Tint = WHITE;
	Flip = {false, false};
}
Sprite::Sprite(Texture2D texture)
{
	Texture = texture;
	TextureDimetions = {static_cast<float>(Texture.width), static_cast<float>(Texture.height)};
	TextureWasAllocatedHere = false;
	Rotation = 0.0f;
	Scale = {1.0f, 1.0f};
	Tint = WHITE;
	Flip = {false, false};
}
Sprite::Sprite(Sprite &&other) noexcept
	: GameObject(std::move(other)), Texture(other.Texture), TextureDimetions(other.TextureDimetions), TextureWasAllocatedHere(other.TextureWasAllocatedHere), Rotation(other.Rotation), Scale(other.Scale), Flip(other.Flip), Tint(other.Tint)
{
	other.Texture = {0, 0, 0, 0, 0};
	other.TextureDimetions = {0.0f, 0.0f};
	other.Rotation = 0.0f;
	other.Scale = {1.0f, 1.0f};
	other.Tint = WHITE;
	other.Flip = {false, false};
}
Sprite &Sprite::operator=(Sprite &&other) noexcept
{
	if (this != &other)
	{
		if (IsTextureValid(Texture) && TextureWasAllocatedHere) UnloadTexture(Texture);
		Position = other.Position;
		Texture = other.Texture;
		TextureWasAllocatedHere = other.TextureWasAllocatedHere;
		TextureDimetions = other.TextureDimetions;
		Rotation = other.Rotation;
		Scale = other.Scale;
		Flip = other.Flip;
		Tint = other.Tint;
		other.Position = {0.0f, 0.0f};
		other.Texture = {0, 0, 0, 0, 0};
		other.TextureDimetions = {0.0f, 0.0f};
		other.TextureWasAllocatedHere = false;
		other.Rotation = 0.0f;
		other.Scale = {1.0f, 1.0f};
		other.Flip = {false, false};
		other.Tint = WHITE;
	}
	return *this;
}
void Sprite::DrawCentered(Rectangle source, const Camera2D &camera) const
{
	if (!IsRectVisibleOnScreen(GetBounds(), camera))
		return;

	float dest_width = fabs(source.width) * Scale.x;
	float dest_height = fabs(source.height) * Scale.y;

	DrawTexturePro(
		Texture,
		Rectangle{source.x, source.y, Flip.first ? -fabs(source.width) : fabs(source.width), Flip.second ? -fabs(source.height) : fabs(source.height)},
		Rectangle{Position.x, Position.y, dest_width, dest_height},
		Vector2{dest_width / 2.0f, dest_height / 2.0f},
		Rotation,
		Tint);
}
void Sprite::DrawCentered(const Camera2D &camera) const
{
	DrawCentered(Rectangle{0.0f, 0.0f, (float)Texture.width, (float)Texture.height}, camera);
}
Rectangle Sprite::GetBounds() const
{
	float w = fabs(static_cast<float>(Texture.width)) * Scale.x;
	float h = fabs(static_cast<float>(Texture.height)) * Scale.y;

	if (Rotation != 0.0f)
	{
		float diag = std::hypot(w, h);
		return {Position.x - diag / 2.0f, Position.y - diag / 2.0f, diag, diag};
	}
	return {Position.x - w / 2.0f, Position.y - h / 2.0f, w, h};
}
void Sprite::SetTexture(Texture2D texture) {
	if (Texture.id == texture.id) return;
	if (IsTextureValid(Texture) && TextureWasAllocatedHere) UnloadTexture(Texture);
	Texture = texture;
	TextureWasAllocatedHere = false;
	TextureDimetions = {static_cast<float>(Texture.width), static_cast<float>(Texture.height)};
}
void Sprite::Draw(const Camera2D &camera) const
{
	if (!IsTextureValid(Texture))
	{
		cerr << "Sprite::Draw() invalid Texture" << '\n';
		return;
	}
	DrawCentered(camera);
}
Sprite::~Sprite()
{
	if (IsTextureValid(Texture) && TextureWasAllocatedHere)
		UnloadTexture(Texture);
}

/******** AtlasSprite ********/
AtlasSprite::AtlasSprite() : Sprite(), Frame(UINT_NAN), Frames(UINT_NAN) {}
AtlasSprite::AtlasSprite(const string &path, unsigned int frames) : Sprite(path), Frames(frames), Frame(0)
{
	if (frames != UINT_NAN)
		AtlasPos.resize(frames);
}
AtlasSprite::AtlasSprite(Image image, unsigned int frames) : Sprite(image), Frames(frames), Frame(0)
{
	if (frames != UINT_NAN)
		AtlasPos.resize(frames);
}
AtlasSprite::AtlasSprite(Texture2D texture, unsigned int frames) : Sprite(texture), Frames(frames), Frame(0)
{
	if (frames != UINT_NAN)
		AtlasPos.resize(frames);
}
Rectangle AtlasSprite::GetBounds() const {
	if (Frame == UINT_NAN || Frame >= AtlasPos.size()) return {0, 0, 0, 0};
		float w = fabs(AtlasPos[Frame].width) * Scale.x;
		float h = fabs(AtlasPos[Frame].height) * Scale.y;

		if (Rotation != 0.0f)
		{
			float diag = std::hypot(w, h);
			return {Position.x - diag / 2.0f, Position.y - diag / 2.0f, diag, diag};
		}
		return {Position.x - w / 2.0f, Position.y - h / 2.0f, w, h};
}
void AtlasSprite::SetFrame(unsigned int frame)
{
	Frame = frame % Frames;
}
void AtlasSprite::ChangeFrame(short int change)
{
	Frame += change;
	Frame = Frame % Frames;
}
void AtlasSprite::Draw(const Camera2D &camera) const
{
	if (!IsTextureValid(Texture) || Frame == UINT_NAN || Frame >= AtlasPos.size())
	{
		cerr << "AtlasSprite::Draw() AtlasSprite not properly initialized" << '\n';
		return;
	}
	DrawCentered(AtlasPos[Frame], camera);
}

/******** Level Sprite ********/
LevelSprite::LevelSprite(Texture2D texture, unsigned int available_frames, bool active)
	: AtlasSprite(texture, available_frames), Active(active) {};

/******** AnimatedSprite ********/
AnimatedSprite::AnimatedSprite() : AtlasSprite(), Timer(0), FramesPerFrame(UINT_NAN) {}
AnimatedSprite::AnimatedSprite(const string &path, unsigned int frames, unsigned int fpf) : AtlasSprite(path, frames), FramesPerFrame(fpf), Timer(0) {}
AnimatedSprite::AnimatedSprite(Image image, unsigned int frames, unsigned int fpf) : AtlasSprite(image, frames), FramesPerFrame(fpf), Timer(0) {}
AnimatedSprite::AnimatedSprite(Texture2D texture, unsigned int frames, unsigned int fpf) : AtlasSprite(texture, frames), FramesPerFrame(fpf), Timer(0) {}
void AnimatedSprite::SetTimer(unsigned int timer)
{
	Timer = timer % FramesPerFrame;
}
void AnimatedSprite::ChangeTimer(short change)
{
	Timer += change;
	Timer = Timer % FramesPerFrame;
}
void AnimatedSprite::UpdateAnimation()
{
	if (Frame == UINT_NAN || Frames == UINT_NAN || FramesPerFrame == UINT_NAN)
	{
		cerr << "AtlasSprite::UpdateAnimation() AnimatedSprite not initialized properly" << '\n';
		return;
	}
	Timer++;
	if (Timer >= FramesPerFrame)
	{
		Frame++;
		if (Frame >= Frames)
			Frame = 0;
		Timer = 0;
	}
}

/******** AnimatedSpriteEx ********/
AnimatedSpriteEx::AnimatedSpriteEx() : AnimatedSprite(), CurrentAnimation(0) {}
AnimatedSpriteEx::AnimatedSpriteEx(const string &path, unsigned int number_of_animations) : AnimatedSprite(path, UINT_NAN, UINT_NAN), CurrentAnimation(0)
{
	AnimationSpan.resize(number_of_animations);
}
AnimatedSpriteEx::AnimatedSpriteEx(Image image, unsigned int number_of_animations) : AnimatedSprite(image, UINT_NAN, UINT_NAN), CurrentAnimation(0)
{
	AnimationSpan.resize(number_of_animations);
}
AnimatedSpriteEx::AnimatedSpriteEx(Texture2D texture, unsigned int number_of_animations) : AnimatedSprite(texture, UINT_NAN, UINT_NAN), CurrentAnimation(0)
{
	AnimationSpan.resize(number_of_animations);
}
void AnimatedSpriteEx::SetAnimation(unsigned int animation)
{
	if (AnimationSpan.empty())
	{
		cerr << "AnimatedSpriteEx::SetAnimation() AnimatedSpriteEx not initialized properly" << '\n';
		return;
	}
	if (animation >= AnimationSpan.size() || AnimationSpan[animation].EndPos < AnimationSpan[animation].StartPos)
	{
		cerr << "AnimatedSpriteEx::SetAnimation() bad argument" << '\n';
		return;
	}
	CurrentAnimation = animation;
	Frame = 0;
	Frames = (AnimationSpan[animation].EndPos - AnimationSpan[animation].StartPos) + 1;
	FramesPerFrame = AnimationSpan[animation].OneFrameLength;
	Timer = 0;
}
void AnimatedSpriteEx::ChangeAnimation(short int change)
{
	if (AnimationSpan.empty())
	{
		cerr << "AnimatedSpriteEx::ChangeAnimation AnimatedSpriteEx not initialized properly" << '\n';
		return;
	}
	if (change >= AnimationSpan.size())
	{
		cerr << "AnimatedSpriteEx::ChangeAnimation bad argument" << '\n';
		return;
	}
	unsigned int animation = CurrentAnimation + change;
	animation = animation % AnimationSpan.size();
	SetAnimation(animation);
}
void AnimatedSpriteEx::Draw(const Camera2D &camera) const
{
	if (!IsTextureValid(Texture) || Frame == UINT_NAN || AnimationSpan.empty())
	{
		cerr << "AnimatedSpriteEx::Draw() AnimatedSpriteEx not initialized properly" << '\n';
		return;
	}
	if (CurrentAnimation >= AnimationSpan.size())
	{
		cerr << "AnimatedSpriteEx::Draw() CurrentAnimation somehow out of bounds (cuz its private)" << '\n';
		return;
	}
	unsigned int atlasIndex = Frame + AnimationSpan[CurrentAnimation].StartPos;
	if (atlasIndex >= AtlasPos.size())
	{
		cerr << "AnimatedSpriteEx::Draw() Frame somehow out of bounds (cuz its private)" << '\n';
		return;
	}

	DrawCentered(AtlasPos[atlasIndex], camera);
}

/******** PhysicsObject ********/
PhysicsObject::PhysicsObject()
{
	Velocity = {0.0f, 0.0f};
	MaxVelocity = {10.0f, 10.0f};
	Friction = 0.5f;
	CurrentCollisionIDs = {};
}
PhysicsObject::PhysicsObject(float friction)
{
	Velocity = {0.0f, 0.0f};
	MaxVelocity = {10.0f, 10.0f};
	Friction = friction;
	CurrentCollisionIDs = {};
}
PhysicsObject::PhysicsObject(float friction, Vector2 max_velocity)
{
	Velocity = {0.0f, 0.0f};
	MaxVelocity = max_velocity;
	Friction = friction;
	CurrentCollisionIDs = {};
}
void PhysicsObject::ApplyFriction(bool affect_y)
{
	if (affect_y)
		Velocity = Vector2Scale(Velocity, Friction);
	else
		Velocity.x = Velocity.x * Friction;
}
void PhysicsObject::ApplyForce(Vector2 force)
{
	Velocity = Vector2Add(Velocity, force);
	Velocity = Vector2Clamp(Velocity, Vector2Negate(MaxVelocity), MaxVelocity);
}
bool PhysicsObject::IsCollidingWithLevel(vector<unsigned int>& level_chunks)
{
	CurrentCollisionIDs.clear();
	if (Level.Geometry.empty() || Level.GeometryCache.empty()) return false;

	static vector<unsigned int> seen_stamp;
	static unsigned int current_stamp = 1;

	if (seen_stamp.size() < Level.Geometry.size())
	{
		seen_stamp.resize(Level.Geometry.size(), 0);
	}
	if (current_stamp == UINT_MAX)
	{
		fill(seen_stamp.begin(), seen_stamp.end(), 0);
		current_stamp = 1;
	}
	else
	{
		++current_stamp;
	}

	const size_t geom_count = Level.Geometry.size();

	for (unsigned int chunk_id : level_chunks)
	{
		if (chunk_id < Level.GeometryCache.size())
		{
			for (unsigned int collider : Level.GeometryCache[chunk_id])
			{
				if (collider < geom_count && seen_stamp[collider] != current_stamp)
				{
					seen_stamp[collider] = current_stamp;

					const LevelHitbox &geom = Level.Geometry[collider];
					if (geom.Active && CheckCollisionRecs(Hitbox, geom.Hitbox))
					{
						CurrentCollisionIDs.push_back(collider);
					}
				}
			}
		}
	}

	return !CurrentCollisionIDs.empty();
}
bool PhysicsObject::IsCollidingWithCurrentColliders() {
	for(unsigned int i : CurrentCollisionIDs) {
		if(i < Level.Geometry.size() && CheckCollisionRecs(Level.Geometry[i].Hitbox, Hitbox)) {
			return true;
		}
	}
	return false;
}
void PhysicsObject::CheckTriggerCollisions(vector<unsigned int>& level_chunks)
{
	CurrentTriggerCollisions.clear();
	if (Level.Triggers.empty() || Level.TriggersCache.empty()) return;

	static vector<unsigned int> seen_stamp;
	static unsigned int current_stamp = 1;

	if (seen_stamp.size() < Level.Triggers.size())
	{
		seen_stamp.resize(Level.Triggers.size(), 0);
	}
	if (current_stamp == UINT_MAX)
	{
		fill(seen_stamp.begin(), seen_stamp.end(), 0);
		current_stamp = 1;
	}
	else
	{
		++current_stamp;
	}

	const size_t trigger_count = Level.Triggers.size();

	for (unsigned int chunk_id : level_chunks)
	{
		if (chunk_id < Level.TriggersCache.size())
		{
			for (unsigned int trigger : Level.TriggersCache[chunk_id])
			{
				if (trigger < trigger_count && seen_stamp[trigger] != current_stamp)
				{
					seen_stamp[trigger] = current_stamp;

					const Trigger &trig = Level.Triggers[trigger];
					if (trig.Active && CheckCollisionRecs(Hitbox, trig.Hitbox))
					{
						CurrentTriggerCollisions.push_back(trigger);
					}
				}
			}
		}
	}
}
void PhysicsObject::MoveAndCollide()
{
	TouchingWall = false;
	Position.x += Velocity.x;
	Hitbox.x = Position.x;
	vector<unsigned int> chunks = GetChunksFromWorldCoordinates(Position.x, Position.y);
	if (IsCollidingWithLevel(chunks))
	{
		short direction = Sign(Velocity.x);
		if (direction != 0)
		{
			while (IsCollidingWithCurrentColliders())
			{
				Position.x -= direction;
				Hitbox.x = Position.x;
			}
		}
		Hitbox.x = Position.x;

		Hitbox.x += direction;
		if (IsCollidingWithCurrentColliders())
			TouchingWall = true;
		Hitbox.x -= direction;

		Velocity.x = 0.0f;
		CurrentCollisionIDs.clear();
	}

	Grounded = false;
	Position.y += Velocity.y;
	Hitbox.y = Position.y;
	chunks = GetChunksFromWorldCoordinates(Position.x, Position.y);
	if (IsCollidingWithLevel(chunks))
	{
		short direction = Sign(Velocity.y);
		if (direction != 0)
		{
			while (IsCollidingWithCurrentColliders())
			{
				Position.y -= direction;
				Hitbox.y = Position.y;
			}
		}
		Hitbox.y = Position.y;

		Hitbox.y += 1.0f;
		if (IsCollidingWithCurrentColliders())
			Grounded = true;
		Hitbox.y -= 1.0f;

		Velocity.y = 0.0f;
		CurrentCollisionIDs.clear();
	}
}
/******* Remove this after gamejam ********/
void PhysicsObject::ExecuteTriggerCode() {
	for(const auto id : CurrentTriggerCollisions) {
		switch(Level.Triggers[id].ID) {
			//logic
		}
	}
}
void ExecuteObjectcode() {
	for (const auto &obj : Level.Objects) {
		obj->Update();
	}
}
void DrawObjects(const Camera2D &camera) {
	for (const auto &obj : Level.Objects) {
			obj->Draw(camera);
	}
}

/******** PhysicsEntity ********/
PhysicsEntity::PhysicsEntity(float friction, Vector2 max_velocity, const string &path, unsigned int number_of_animations)
	: PhysicsObject(friction, max_velocity), AnimatedSpriteEx(path, number_of_animations) {}

PhysicsEntity::PhysicsEntity(float friction, Vector2 max_velocity, Image image, unsigned int number_of_animations)
	: PhysicsObject(friction, max_velocity), AnimatedSpriteEx(image, number_of_animations) {}

PhysicsEntity::PhysicsEntity(float friction, Vector2 max_velocity, Texture2D texture, unsigned int number_of_animations)
	: PhysicsObject(friction, max_velocity), AnimatedSpriteEx(texture, number_of_animations) {}


/******** Standalone Functions ********/
bool IsRectVisibleOnScreen(const Rectangle rect, const Rectangle view)
{
	return CheckCollisionRecs(rect, view);
}
bool IsRectVisibleOnScreen(const Rectangle rect, const Camera2D &camera)
{
	Vector2 topLeft = GetScreenToWorld2D((Vector2){0, 0}, camera);
	Vector2 bottomRight = GetScreenToWorld2D(
		(Vector2){(float)GetScreenWidth(), (float)GetScreenHeight()},
		camera);

	Rectangle view = {
		topLeft.x,
		topLeft.y,
		bottomRight.x - topLeft.x,
		bottomRight.y - topLeft.y};

	return CheckCollisionRecs(rect, view);
}
