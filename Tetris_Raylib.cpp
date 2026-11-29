#include "raylib.h"
#include <cmath>
#include <cctype>
#include <fstream>
#include <string>
#include <random>
using namespace std;

const int LB_SIZE = 10;
const double LOCK_DELAY = 0.5;
const int MAX_LOCK_RESETS = 15;

const int WIN_W = 780;
const int WIN_H = 700;
const int CELL = 30;
const int BOARD_X = 30;
const int BOARD_Y = 50;
const int PANEL_X = 370;
const int CONTROLS_X = 570;

const int SCREEN_MENU = 0;
const int SCREEN_PLAYING = 1;
const int SCREEN_PAUSE = 2;
const int SCREEN_SHOP = 3;
const int SCREEN_BUY_BLOCK = 4;
const int SCREEN_BOMB = 5;
const int SCREEN_NAME = 6;
const int SCREEN_END = 7;
const int SCREEN_LEADERBOARD = 8;
const int SCREEN_CONTROLS = 9;

const int MAX_JOKES = 100;
const double JOKE_SHOW = 8.0;
const int JOKE_ANY = 0;
const int JOKE_BUY_BLOCK = 1;
const int JOKE_BUY_BOMB = 2;
const int JOKE_PLACE_BOMB = 3;
const int JOKE_NOT_ENOUGH = 4;
const int JOKE_DANGER = 5;
const int JOKE_NEW_RECORD = 6;

const int DANGER_HEIGHT = 16;

const int FIRE_COMBO = 3;

const int SND_LINE = 0;
const int SND_TETRIS = 1;
const int SND_BOMB = 2;
const int SND_OVER = 3;
const int SND_BUY = 4;
const int SND_FIRE = 5;
const int SND_DROP = 6;
const int SND_COUNT = 7;

string names[LB_SIZE];
int scores[LB_SIZE] = { 0 };
int grid[20][10] = { 0 };
int next_block;
int score = 0;
bool quit_early = false;
int block_cost = 100;
int bomb_cost = 250;
int bombs = 0;
int total_earned = 0;
random_device rd;
mt19937 gen(rd());
int bag[7];
int bag_pos = 7;

int cur_type = 1;
int cur_rot = 0;
int cur_r = 0;
int cur_c = 0;
bool piece_active = false;
bool grounded = false;
int lock_resets = 0;

int shapes[8][4][4][4];
int box_size[8] = { 0, 4, 2, 3, 3, 3, 3, 3 };
int kicks_jlstz[4][5][2] = {
	{ {0,0}, {-1,0}, {-1,1},  {0,-2}, {-1,-2} },
	{ {0,0}, {1,0},  {1,-1},  {0,2},  {1,2}   },
	{ {0,0}, {1,0},  {1,1},   {0,-2}, {1,-2}  },
	{ {0,0}, {-1,0}, {-1,-1}, {0,2},  {-1,2}  }
};
int kicks_i[4][5][2] = {
	{ {0,0}, {-2,0}, {1,0},  {-2,-1}, {1,2}   },
	{ {0,0}, {-1,0}, {2,0},  {-1,2},  {2,-1}  },
	{ {0,0}, {2,0},  {-1,0}, {2,1},   {-1,-2} },
	{ {0,0}, {1,0},  {-2,0}, {1,-2},  {-2,1}  }
};

double play_time = 0;
double fall_timer = 0;
double lock_timer = 0;
double hold_time[8] = { 0 };

int screen = SCREEN_MENU;
bool running = true;
int bomb_r = 10;
int bomb_c = 4;
string bomb_message = "";
string shop_message = "";
string end_title = "GAME OVER";
char name_buf[16] = "";
int name_len = 0;
double name_delay = 0;
bool record_beaten = false;
bool was_in_danger = false;
bool shop_from_game = false;

string jokes[MAX_JOKES];
int joke_type[MAX_JOKES];
bool joke_used[MAX_JOKES] = { false };
int joke_count = 0;
string joke_text = "";
double joke_until = 0;
string jokes_file = "";

int combo = 0;

Sound sounds[SND_COUNT];
bool audio_ok = false;

Color bg_color = { 22, 22, 30, 255 };
Color panel_color = { 40, 40, 56, 255 };
Color board_color = { 14, 14, 20, 255 };
Color piece_colors[8] = {
	{ 0, 0, 0, 255 },
	{ 0, 220, 230, 255 },     // I
	{ 245, 215, 40, 255 },    // O
	{ 170, 80, 220, 255 },    // T
	{ 70, 205, 80, 255 },     // S
	{ 235, 65, 65, 255 },     // Z
	{ 65, 105, 235, 255 },    // J
	{ 245, 150, 40, 255 }     // L
};

void load_leaderboard() {
	ifstream file("leaderboard.txt");
	int i = 0;
	while (i < LB_SIZE && file >> scores[i]) {
		getline(file, names[i]);
		if (!names[i].empty() && names[i][0] == ' ') {
			names[i].erase(0, 1);
		}
		i++;
	}
}

void save_leaderboard() {
	ofstream file("leaderboard.txt");
	for (int i = 0; i < LB_SIZE; i++) {
		if (scores[i] > 0) {
			file << scores[i] << " " << names[i] << endl;
		}
	}
}

int addtoleaderboard(string name, int new_score) {
	int rank = -1;
	for (int i = 0; i < LB_SIZE; i++) {
		if (new_score > scores[i]) {
			rank = i;
			break;
		}
	}
	if (rank == -1) {
		return 0;
	}

	for (int i = LB_SIZE - 1; i > rank; i--) {
		scores[i] = scores[i - 1];
		names[i] = names[i - 1];
	}

	names[rank] = name;
	scores[rank] = new_score;
	return rank + 1;
}

int high_score() {
	return (score > scores[0]) ? score : scores[0];
}

bool qualifies(int new_score) {
	return new_score > scores[LB_SIZE - 1];
}

string clean_name(string name) {
	size_t first = name.find_first_not_of(" \t\r");
	if (first == string::npos) {
		return "Player";
	}
	size_t last_char = name.find_last_not_of(" \t\r");
	name = name.substr(first, last_char - first + 1);
	if (name.size() > 15) {
		name = name.substr(0, 15);
	}
	return name;
}

Sound make_sound(double f_start, double f_end, double seconds, int kind) {
	const int RATE = 22050;
	const double TWO_PI = 6.283185307179586;
	int n = (int)(seconds * RATE);
	short* data = new short[n];
	uniform_int_distribution<int> noise(-1000, 1000);
	double phase = 0;
	double amp = (kind == 1) ? 7000.0 : 14000.0;

	for (int i = 0; i < n; i++) {
		double t = (double)i / n;
		double f = f_start + (f_end - f_start) * t;
		phase += TWO_PI * f / RATE;

		double v;
		if (kind == 0) {
			v = sin(phase);
		}
		else if (kind == 1) {
			v = (sin(phase) >= 0) ? 1.0 : -1.0;
		}
		else {
			v = 0.7 * (noise(gen) / 1000.0) + 0.5 * sin(phase);
		}

		double env = 1.0 - t;
		if (kind == 2) {
			env = env * env;
		}
		if (i < 200) {
			env = env * (i / 200.0);
		}
		data[i] = (short)(v * env * amp);
	}

	Wave w;
	w.frameCount = n;
	w.sampleRate = RATE;
	w.sampleSize = 16;
	w.channels = 1;
	w.data = data;
	Sound s = LoadSoundFromWave(w);
	delete[] data;
	return s;
}

void init_sounds() {
	InitAudioDevice();
	audio_ok = IsAudioDeviceReady();
	if (!audio_ok) {
		return;
	}
	sounds[SND_LINE] = make_sound(400, 1100, 0.25, 0);     // rising chirp
	sounds[SND_TETRIS] = make_sound(500, 1600, 0.45, 1);   // bigger, brighter chirp
	sounds[SND_BOMB] = make_sound(110, 40, 0.7, 2);        // explosion
	sounds[SND_OVER] = make_sound(440, 110, 1.0, 1);       // falling tone
	sounds[SND_BUY] = make_sound(800, 1200, 0.12, 0);      // short blip
	sounds[SND_FIRE] = make_sound(600, 1500, 0.3, 0);      // whoosh up
	sounds[SND_DROP] = make_sound(160, 60, 0.12, 0);       // thud
}

void close_sounds() {
	if (audio_ok) {
		for (int i = 0; i < SND_COUNT; i++) {
			UnloadSound(sounds[i]);
		}
		CloseAudioDevice();
	}
}

void play_sfx(int id) {
	if (audio_ok) {
		PlaySound(sounds[id]);
	}
}

string trim_text(string s) {
	size_t first = s.find_first_not_of(" \t\r\n");
	if (first == string::npos) {
		return "";
	}
	size_t last = s.find_last_not_of(" \t\r\n");
	return s.substr(first, last - first + 1);
}

int tag_to_type(string tag) {
	string t = "";
	for (size_t i = 0; i < tag.size(); i++) {
		char ch = tag[i];
		if (ch != ' ' && ch != '_' && ch != '-') {
			t += (char)toupper((unsigned char)ch);
		}
	}
	if (t == "BUYBLOCK") return JOKE_BUY_BLOCK;
	if (t == "BUYBOMB") return JOKE_BUY_BOMB;
	if (t == "PLACEBOMB") return JOKE_PLACE_BOMB;
	if (t == "NOTENOUGH") return JOKE_NOT_ENOUGH;
	if (t == "DANGER") return JOKE_DANGER;
	if (t == "NEWRECORD") return JOKE_NEW_RECORD;
	if (t == "ANY") return JOKE_ANY;
	return -1;
}

string ascii_only(string s) {
	string out = "";
	for (size_t i = 0; i < s.size(); i++) {
		unsigned char ch = (unsigned char)s[i];
		if (ch < 128) {
			if (ch == '\t') {
				out += ' ';
			}
			else if (ch >= 32) {
				out += (char)ch;
			}
		}
		else if (ch == 0xE2 && i + 2 < s.size() && (unsigned char)s[i + 1] == 0x80) {
			unsigned char k = (unsigned char)s[i + 2];
			if (k == 0x98 || k == 0x99) out += '\'';
			else if (k == 0x9C || k == 0x9D) out += '"';
			else if (k == 0x93 || k == 0x94) out += '-';
			i += 2;
		}
	}
	return out;
}

void load_jokes() {
	const int PATHS = 4;
	const char* paths[PATHS] = { "Joker.txt", "joker.txt", "../Joker.txt", "../../Joker.txt" };

	ifstream file;
	jokes_file = "";
	for (int p = 0; p < PATHS; p++) {
		file.open(paths[p]);
		if (file.is_open()) {
			jokes_file = paths[p];
			break;
		}
		file.clear();
	}

	string line;
	joke_count = 0;
	while (joke_count < MAX_JOKES && getline(file, line)) {
		jokes[joke_count] = "";
		joke_type[joke_count] = -1;
		joke_used[joke_count] = false;

		line = trim_text(ascii_only(line));
		if (!line.empty() && line[0] != '#') {
			int type = JOKE_ANY;
			size_t bar = line.find('|');
			if (bar != string::npos) {
				int t = tag_to_type(trim_text(line.substr(0, bar)));
				if (t != -1) {
					type = t;
					line = trim_text(line.substr(bar + 1));
				}
			}
			if (!line.empty()) {
				jokes[joke_count] = line;
				joke_type[joke_count] = type;
			}
		}
		joke_count++;
	}
}

int count_jokes(int type, bool only_unused) {
	int count = 0;
	for (int i = 0; i < joke_count; i++) {
		if (joke_type[i] == type && (!only_unused || !joke_used[i])) {
			count++;
		}
	}
	return count;
}

int usable_jokes() {
	int n = 0;
	for (int i = 0; i < joke_count; i++) {
		if (joke_type[i] >= 0) {
			n++;
		}
	}
	return n;
}

bool get_joke(int event, string& text) {
	int pool = event;
	if (count_jokes(pool, false) == 0) {
		pool = JOKE_ANY;
	}
	if (count_jokes(pool, false) == 0) {
		return false;
	}

	if (count_jokes(pool, true) == 0) {
		for (int i = 0; i < joke_count; i++) {
			if (joke_type[i] == pool) {
				joke_used[i] = false;
			}
		}
	}

	int unused = count_jokes(pool, true);
	uniform_int_distribution<int> d(1, unused);
	int pick = d(gen);
	for (int i = 0; i < joke_count; i++) {
		if (joke_type[i] == pool && !joke_used[i]) {
			pick--;
			if (pick == 0) {
				joke_used[i] = true;
				text = jokes[i];
				return true;
			}
		}
	}
	return false;
}

void show_joke(int event) {
	string text;
	if (get_joke(event, text)) {
		joke_text = text;
		joke_until = GetTime() + JOKE_SHOW;
	}
}

bool fire_active() {
	return combo >= FIRE_COMBO;
}

void update_combo(int lines) {
	bool was_on = fire_active();
	if (lines > 0) {
		combo++;
	}
	else {
		combo = 0;
	}
	if (fire_active() && !was_on) {
		play_sfx(SND_FIRE);
	}
}

void earn(int pts) {
	if (pts <= 0) {
		return;
	}
	score += pts;
	total_earned += pts;

	if (!record_beaten && scores[0] > 0 && score > scores[0]) {
		record_beaten = true;
		show_joke(JOKE_NEW_RECORD);
	}
}

bool pay(int& balance, int cost) {
	if (balance < cost) {
		return false;
	}
	balance -= cost;
	return true;
}

void init_shapes() {
	for (int t = 0; t < 8; t++)
		for (int r = 0; r < 4; r++)
			for (int i = 0; i < 4; i++)
				for (int j = 0; j < 4; j++)
					shapes[t][r][i][j] = 0;

	// I
	shapes[1][0][1][0] = 1; shapes[1][0][1][1] = 1; shapes[1][0][1][2] = 1; shapes[1][0][1][3] = 1;
	// O
	shapes[2][0][0][0] = 1; shapes[2][0][0][1] = 1; shapes[2][0][1][0] = 1; shapes[2][0][1][1] = 1;
	// T
	shapes[3][0][0][1] = 1; shapes[3][0][1][0] = 1; shapes[3][0][1][1] = 1; shapes[3][0][1][2] = 1;
	// S
	shapes[4][0][0][1] = 1; shapes[4][0][0][2] = 1; shapes[4][0][1][0] = 1; shapes[4][0][1][1] = 1;
	// Z
	shapes[5][0][0][0] = 1; shapes[5][0][0][1] = 1; shapes[5][0][1][1] = 1; shapes[5][0][1][2] = 1;
	// J
	shapes[6][0][0][0] = 1; shapes[6][0][1][0] = 1; shapes[6][0][1][1] = 1; shapes[6][0][1][2] = 1;
	// L
	shapes[7][0][0][2] = 1; shapes[7][0][1][0] = 1; shapes[7][0][1][1] = 1; shapes[7][0][1][2] = 1;

	for (int t = 1; t <= 7; t++) {
		int n = box_size[t];
		for (int r = 1; r < 4; r++) {
			for (int i = 0; i < n; i++) {
				for (int j = 0; j < n; j++) {
					if (shapes[t][r - 1][i][j] == 1) {
						shapes[t][r][j][n - 1 - i] = 1;
					}
				}
			}
		}
	}
}

void refill_bag() {
	for (int i = 0; i < 7; i++) {
		bag[i] = i + 1;
	}
	for (int i = 6; i > 0; i--) {
		uniform_int_distribution<int> d(0, i);
		int k = d(gen);
		int temp = bag[i];
		bag[i] = bag[k];
		bag[k] = temp;
	}
	bag_pos = 0;
}

int next_from_bag() {
	if (bag_pos >= 7) {
		refill_bag();
	}
	return bag[bag_pos++];
}

int fits(int type, int rot, int r, int c) {
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			if (shapes[type][rot][i][j] == 1) {
				int gr = r + i;
				int gc = c + j;
				if (gr < 0 || gr > 19 || gc < 0 || gc > 9 || grid[gr][gc] != 0) {
					return 0;
				}
			}
		}
	}
	return 1;
}

int piece_at(int rr, int cc, int r0, int c0) {
	int i = rr - r0;
	int j = cc - c0;
	if (i < 0 || i > 3 || j < 0 || j > 3) {
		return 0;
	}
	return shapes[cur_type][cur_rot][i][j];
}

int ghost_row() {
	int r = cur_r;
	while (fits(cur_type, cur_rot, r + 1, cur_c)) {
		r++;
	}
	return r;
}

int spawn_piece() {
	cur_type = next_block;
	next_block = next_from_bag();
	cur_rot = 0;
	cur_r = 0;
	cur_c = (box_size[cur_type] == 2) ? 4 : 3;
	grounded = false;
	lock_timer = 0;
	fall_timer = 0;
	lock_resets = 0;
	piece_active = true;

	if (!fits(cur_type, cur_rot, cur_r, cur_c)) {
		piece_active = false;
		return 0;
	}
	return 1;
}

void lock_piece() {
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			if (shapes[cur_type][cur_rot][i][j] == 1) {
				grid[cur_r + i][cur_c + j] = cur_type;
			}
		}
	}
	piece_active = false;
}

int highest_line() {
	for (int i = 0; i < 20; i++) {
		for (int j = 0; j < 10; j++) {
			if (grid[i][j] != 0) {
				return 20 - i;
			}
		}
	}
	return 0;
}

int move_sideways(int dir) {
	if (fits(cur_type, cur_rot, cur_r, cur_c + dir)) {
		cur_c += dir;
		return 1;
	}
	return 0;
}

int rotate_piece(int dir) {
	if (cur_type == 2) {
		return 0;
	}

	int new_rot = (cur_rot + dir + 4) % 4;
	int t = (dir == 1) ? cur_rot : new_rot;

	for (int k = 0; k < 5; k++) {
		int dx, dy;
		if (cur_type == 1) {
			dx = kicks_i[t][k][0];
			dy = kicks_i[t][k][1];
		}
		else {
			dx = kicks_jlstz[t][k][0];
			dy = kicks_jlstz[t][k][1];
		}
		dx *= dir;
		dy *= dir;

		int nr = cur_r - dy;
		int nc = cur_c + dx;
		if (fits(cur_type, new_rot, nr, nc)) {
			cur_rot = new_rot;
			cur_r = nr;
			cur_c = nc;
			return 1;
		}
	}
	return 0;
}

void reset_lock_timer() {
	if (grounded && lock_resets < MAX_LOCK_RESETS) {
		lock_timer = 0;
		lock_resets++;
	}
}

int clear_lines() {
	int cleared = 0;
	for (int i = 19; i >= 0; i--) {
		bool full = true;
		for (int j = 0; j < 10; j++) {
			if (grid[i][j] == 0) {
				full = false;
			}
		}

		if (full) {
			for (int r = i; r > 0; r--) {
				for (int c = 0; c < 10; c++) {
					grid[r][c] = grid[r - 1][c];
				}
			}
			for (int c = 0; c < 10; c++) {
				grid[0][c] = 0;
			}
			cleared++;
			i++;
		}
	}
	return cleared;
}

double current_multiplier() {
	return 1.0 + 0.5 * (total_earned / 500);
}

double current_speed() {
	return 1.0 + 0.5 * (total_earned / 500);
}

double current_delay() {
	return 1.0 / current_speed();
}

int points_calculation(int lines) {
	if (lines <= 0) {
		return 0;
	}
	int base = (10 * lines) + (5 * (lines - 1));
	return (int)(base * current_multiplier() + 0.5);
}

int time_elapsed() {
	return (int)play_time;
}

void explode_bomb(int cr, int cc) {
	for (int i = cr - 1; i <= cr + 1; i++) {
		for (int j = cc - 1; j <= cc + 1; j++) {
			if (i >= 0 && i <= 19 && j >= 0 && j <= 9) {
				grid[i][j] = 0;
			}
		}
	}
}

void collapse_blocks(int cr, int cc) {
	int bottom = cr + 1;
	if (bottom > 19) {
		bottom = 19;
	}

	for (int j = cc - 1; j <= cc + 1; j++) {
		if (j < 0 || j > 9) {
			continue;
		}

		int target = 19;
		for (int i = 19; i >= 0; i--) {
			if (piece_active && piece_at(i, j, cur_r, cur_c)) {
				target = i - 1;
			}
			else if (grid[i][j] != 0) {
				if (i > bottom) {
					target = i - 1;
				}
				else {
					if (i != target) {
						grid[target][j] = grid[i][j];
						grid[i][j] = 0;
					}
					target--;
				}
			}
		}
	}
}

void apply_bomb(int cr, int cc) {
	explode_bomb(cr, cc);
	collapse_blocks(cr, cc);

	int lines = clear_lines();
	earn(points_calculation(lines));

	while (piece_active && cur_r > 0 && !fits(cur_type, cur_rot, cur_r, cur_c)) {
		cur_r--;
	}
}

void reset_game() {
	for (int i = 0; i < 20; i++) {
		for (int j = 0; j < 10; j++) {
			grid[i][j] = 0;
		}
	}
	score = 0;
	bombs = 0;
	total_earned = 0;
	play_time = 0;
	quit_early = false;
	piece_active = false;
	grounded = false;
	lock_resets = 0;
	for (int k = 0; k < 8; k++) {
		hold_time[k] = 0;
	}
	bag_pos = 7;
	next_block = next_from_bag();

	combo = 0;
	was_in_danger = false;
	record_beaten = false;
	joke_until = 0;
	joke_text = "";
}

void start_new_game() {
	reset_game();
	spawn_piece();
	screen = SCREEN_PLAYING;
}

void end_game(string title) {
	end_title = title;
	piece_active = false;

	if (!quit_early) {
		play_sfx(SND_OVER);
	}

	if (score > 0 && !quit_early && qualifies(score)) {
		name_len = 0;
		name_buf[0] = '\0';
		name_delay = 0.4;
		screen = SCREEN_NAME;
	}
	else {
		screen = SCREEN_END;
	}
}

void finish_piece() {
	lock_piece();
	int lines = clear_lines();
	earn(points_calculation(lines));
	update_combo(lines);

	bool danger_now = highest_line() >= DANGER_HEIGHT;
	bool danger_started = danger_now && !was_in_danger;
	was_in_danger = danger_now;

	if (lines == 4) {
		play_sfx(SND_TETRIS);
	}
	else if (lines > 0) {
		play_sfx(SND_LINE);
	}

	if (danger_started) {
		show_joke(JOKE_DANGER);
	}

	if (!spawn_piece()) {
		end_game("GAME OVER");
	}
}

bool key_repeat(int slot, int key1, int key2, double dt) {
	if (IsKeyPressed(key1) || IsKeyPressed(key2)) {
		hold_time[slot] = 0;
		return true;
	}
	if (IsKeyDown(key1) || IsKeyDown(key2)) {
		double before = hold_time[slot] - 0.17;
		hold_time[slot] += dt;
		double after = hold_time[slot] - 0.17;
		if (after >= 0) {
			if (before < 0 || (int)(after / 0.05) > (int)(before / 0.05)) {
				return true;
			}
		}
	}
	else {
		hold_time[slot] = 0;
	}
	return false;
}

void update_playing(float dt) {
	if (!piece_active) {
		return;
	}
	play_time += dt;

	if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)) {
		screen = SCREEN_PAUSE;
		return;
	}
	if (IsKeyPressed(KEY_TAB)) {
		shop_message = "";
		shop_from_game = true;
		screen = SCREEN_SHOP;
		return;
	}
	if (IsKeyPressed(KEY_B) && bombs > 0) {
		bomb_r = 10;
		bomb_c = 4;
		bomb_message = "";
		screen = SCREEN_BOMB;
		return;
	}

	if (key_repeat(0, KEY_A, KEY_LEFT, dt)) {
		if (move_sideways(-1)) {
			reset_lock_timer();
		}
	}
	if (key_repeat(1, KEY_D, KEY_RIGHT, dt)) {
		if (move_sideways(1)) {
			reset_lock_timer();
		}
	}
	if (IsKeyPressed(KEY_E) || IsKeyPressed(KEY_UP)) {
		if (rotate_piece(1)) {
			reset_lock_timer();
		}
	}
	if (IsKeyPressed(KEY_W)) {
		if (rotate_piece(-1)) {
			reset_lock_timer();
		}
	}
	if (key_repeat(2, KEY_S, KEY_DOWN, dt)) {
		if (fits(cur_type, cur_rot, cur_r + 1, cur_c)) {
			cur_r++;
			earn(1);
		}
	}
	if (IsKeyPressed(KEY_SPACE)) {
		int cells = 0;
		while (fits(cur_type, cur_rot, cur_r + 1, cur_c)) {
			cur_r++;
			cells++;
		}
		earn(cells);
		if (cells > 0) {
			play_sfx(SND_DROP);
		}
		finish_piece();
		return;
	}

	bool on_ground = !fits(cur_type, cur_rot, cur_r + 1, cur_c);
	if (on_ground) {
		if (!grounded) {
			grounded = true;
			lock_timer = 0;
		}
		fall_timer = 0;
		lock_timer += dt;
		if (lock_timer >= LOCK_DELAY) {
			finish_piece();
		}
	}
	else {
		grounded = false;
		fall_timer += dt;
		double delay = current_delay();
		while (fall_timer >= delay && fits(cur_type, cur_rot, cur_r + 1, cur_c)) {
			fall_timer -= delay;
			cur_r++;
			lock_resets = 0;
		}
	}
}

void update_bomb(float dt) {
	if (IsKeyPressed(KEY_ESCAPE)) {
		screen = SCREEN_PLAYING;
		return;
	}

	if (key_repeat(3, KEY_A, KEY_LEFT, dt) && bomb_c > 0) {
		bomb_c--;
	}
	if (key_repeat(4, KEY_D, KEY_RIGHT, dt) && bomb_c < 9) {
		bomb_c++;
	}
	if (key_repeat(5, KEY_W, KEY_UP, dt) && bomb_r > 0) {
		bomb_r--;
	}
	if (key_repeat(6, KEY_S, KEY_DOWN, dt) && bomb_r < 19) {
		bomb_r++;
	}

	Vector2 m = GetMousePosition();
	bool over_board = (m.x >= BOARD_X && m.x < BOARD_X + 10 * CELL && m.y >= BOARD_Y && m.y < BOARD_Y + 20 * CELL);
	Vector2 d = GetMouseDelta();
	if (over_board && (d.x != 0 || d.y != 0)) {
		bomb_c = (int)((m.x - BOARD_X) / CELL);
		bomb_r = (int)((m.y - BOARD_Y) / CELL);
	}

	bool place = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
	if (over_board && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
		bomb_c = (int)((m.x - BOARD_X) / CELL);
		bomb_r = (int)((m.y - BOARD_Y) / CELL);
		place = true;
	}

	if (place) {
		if (grid[bomb_r][bomb_c] != 0) {
			bomb_message = "That cell isn't empty.";
		}
		else if (piece_active && piece_at(bomb_r, bomb_c, cur_r, cur_c)) {
			bomb_message = "The falling piece is there.";
		}
		else {
			apply_bomb(bomb_r, bomb_c);
			bombs--;
			play_sfx(SND_BOMB);
			was_in_danger = highest_line() >= DANGER_HEIGHT;
			show_joke(JOKE_PLACE_BOMB);
			screen = SCREEN_PLAYING;
		}
	}
}

void draw_centered(const char* text, int cx, int y, int size, Color c) {
	int w = MeasureText(text, size);
	DrawText(text, cx - w / 2, y, size, c);
}

void draw_wrapped(const string& text, int x, int y, int max_w, int size, Color c) {
	string line = "";
	string word = "";
	int ly = y;

	for (size_t i = 0; i <= text.size(); i++) {
		if (i == text.size() || text[i] == ' ') {
			if (!word.empty()) {
				string test = line.empty() ? word : line + " " + word;
				if (!line.empty() && MeasureText(test.c_str(), size) > max_w) {
					DrawText(line.c_str(), x, ly, size, c);
					ly += size + 3;
					line = word;
				}
				else {
					line = test;
				}
				word = "";
			}
		}
		else {
			word += text[i];
		}
	}
	if (!line.empty()) {
		DrawText(line.c_str(), x, ly, size, c);
	}
}

bool button(const char* text, int x, int y, int w, int h) {
	Rectangle r = { (float)x, (float)y, (float)w, (float)h };
	bool hover = CheckCollisionPointRec(GetMousePosition(), r);

	Color fill = hover ? Color{ 80, 80, 120, 255 } : Color{ 55, 55, 85, 255 };
	DrawRectangleRec(r, fill);
	DrawRectangleLinesEx(r, 2, hover ? WHITE : GRAY);
	int tw = MeasureText(text, 24);
	DrawText(text, x + (w - tw) / 2, y + (h - 24) / 2, 24, WHITE);

	return hover && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}

void draw_cell(int x, int y, int size, Color c) {
	DrawRectangle(x + 1, y + 1, size - 2, size - 2, c);
	DrawRectangle(x + 1, y + 1, size - 2, size / 6 + 1, Fade(WHITE, 0.35f));
	DrawRectangle(x + 1, y + size - size / 6 - 2, size - 2, size / 6 + 1, Fade(BLACK, 0.25f));
}

void draw_shape(int type, int x, int y, int size) {
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			if (shapes[type][0][i][j] == 1) {
				draw_cell(x + j * size, y + i * size, size, piece_colors[type]);
			}
		}
	}
}

void draw_control(int y, const char* key, const char* action) {
	DrawText(key, CONTROLS_X, y, 16, GOLD);
	DrawText(action, CONTROLS_X + 95, y, 16, LIGHTGRAY);
}

void draw_flame(int cx, int cy, float s) {
	float flick = 1.0f + 0.12f * (float)sin(GetTime() * 18.0);

	Color outer = { 235, 85, 20, 255 };
	DrawCircle(cx, cy + (int)(6 * s), 11 * s, outer);
	DrawTriangle(Vector2{ (float)cx, cy - 22 * s * flick },
		Vector2{ cx - 10 * s, (float)cy + 2 * s },
		Vector2{ cx + 10 * s, (float)cy + 2 * s }, outer);

	Color inner = { 255, 220, 70, 255 };
	DrawCircle(cx, cy + (int)(8 * s), 6 * s, inner);
	DrawTriangle(Vector2{ (float)cx, cy - 8 * s * flick },
		Vector2{ cx - 5 * s, (float)cy + 6 * s },
		Vector2{ cx + 5 * s, (float)cy + 6 * s }, inner);
}

void draw_joke(int x, int y, int w, int h) {
	if (joke_text.empty() || GetTime() >= joke_until) {
		return;
	}
	DrawRectangle(x, y, w, h, panel_color);
	DrawRectangleLines(x, y, w, h, GOLD);
	DrawText("JOKER", x + 10, y + 6, 16, GOLD);
	draw_wrapped(joke_text, x + 10, y + 28, w - 20, 16, WHITE);
}

void draw_joke_panel(int x, int y, int w, int h) {
	DrawRectangle(x, y, w, h, panel_color);
	bool showing = !joke_text.empty() && GetTime() < joke_until;

	if (showing) {
		DrawRectangleLines(x, y, w, h, GOLD);
		DrawText("JOKER", x + 10, y + 6, 16, GOLD);
		draw_wrapped(joke_text, x + 10, y + 28, w - 20, 16, WHITE);
	}
	else {
		DrawRectangleLines(x, y, w, h, GRAY);
		DrawText("JOKER", x + 10, y + 6, 16, GRAY);
		if (jokes_file.empty()) {
			draw_wrapped("Joker.txt not found. Put it in the same folder as leaderboard.txt.", x + 10, y + 28, w - 20, 16, RED);
		}
		else if (usable_jokes() == 0) {
			draw_wrapped("Joker.txt was found but has no jokes in it.", x + 10, y + 28, w - 20, 16, RED);
		}
		else {
			draw_wrapped("A joke shows up here when you shop, place a bomb, get in danger, or beat the record.", x + 10, y + 28, w - 20, 16, GRAY);
		}
	}
}

void draw_leaderboard(int cx, int y) {
	int left = cx - 210;
	int right = cx + 210;
	DrawRectangle(left - 15, y - 10, 450, 10 * 30 + 20, panel_color);

	if (scores[0] == 0) {
		draw_centered("No scores yet.", cx, y + 130, 22, LIGHTGRAY);
		return;
	}

	for (int i = 0; i < LB_SIZE; i++) {
		if (scores[i] > 0) {
			int ry = y + i * 30;
			DrawText(TextFormat("%d.", i + 1), left, ry, 22, GOLD);
			DrawText(names[i].c_str(), left + 45, ry, 22, WHITE);
			const char* s = TextFormat("%d", scores[i]);
			DrawText(s, right - MeasureText(s, 22), ry, 22, WHITE);
		}
	}
}

void draw_game(int mode) {
	int bw = 10 * CELL;
	int bh = 20 * CELL;

	DrawRectangle(BOARD_X - 6, BOARD_Y - 6, bw + 12, bh + 12, panel_color);
	DrawRectangle(BOARD_X, BOARD_Y, bw, bh, board_color);
	for (int i = 0; i <= 20; i++) {
		DrawLine(BOARD_X, BOARD_Y + i * CELL, BOARD_X + bw, BOARD_Y + i * CELL, Fade(WHITE, 0.06f));
	}
	for (int j = 0; j <= 10; j++) {
		DrawLine(BOARD_X + j * CELL, BOARD_Y, BOARD_X + j * CELL, BOARD_Y + bh, Fade(WHITE, 0.06f));
	}

	bool danger = highest_line() >= DANGER_HEIGHT;
	float danger_glow = 0.30f + 0.20f * (float)sin(GetTime() * 6.0);
	for (int i = 0; i < 20; i++) {
		for (int j = 0; j < 10; j++) {
			if (grid[i][j] != 0) {
				draw_cell(BOARD_X + j * CELL, BOARD_Y + i * CELL, CELL, piece_colors[grid[i][j]]);
				if (danger) {
					DrawRectangle(BOARD_X + j * CELL + 1, BOARD_Y + i * CELL + 1, CELL - 2, CELL - 2, Fade(RED, danger_glow));
				}
			}
		}
	}

	if (piece_active) {
		int ghost_r = ghost_row();
		for (int i = 0; i < 4; i++) {
			for (int j = 0; j < 4; j++) {
				if (shapes[cur_type][cur_rot][i][j] == 1) {
					int gx = BOARD_X + (cur_c + j) * CELL;
					int gy = BOARD_Y + (ghost_r + i) * CELL;
					DrawRectangle(gx + 2, gy + 2, CELL - 4, CELL - 4, Fade(piece_colors[cur_type], 0.18f));
					DrawRectangleLines(gx + 2, gy + 2, CELL - 4, CELL - 4, piece_colors[cur_type]);
				}
			}
		}
		for (int i = 0; i < 4; i++) {
			for (int j = 0; j < 4; j++) {
				if (shapes[cur_type][cur_rot][i][j] == 1) {
					draw_cell(BOARD_X + (cur_c + j) * CELL, BOARD_Y + (cur_r + i) * CELL, CELL, piece_colors[cur_type]);
				}
			}
		}
	}

	if (danger) {
		float a = 0.12f + 0.10f * (float)sin(GetTime() * 6.0);
		DrawRectangle(BOARD_X, BOARD_Y, bw, 4 * CELL, Fade(RED, a));
	}

	if (mode == 2) {
		for (int i = bomb_r - 1; i <= bomb_r + 1; i++) {
			for (int j = bomb_c - 1; j <= bomb_c + 1; j++) {
				if (i >= 0 && i <= 19 && j >= 0 && j <= 9) {
					int x = BOARD_X + j * CELL;
					int y = BOARD_Y + i * CELL;
					if (grid[i][j] != 0) {
						DrawRectangle(x, y, CELL, CELL, Fade(RED, 0.6f));
						DrawLine(x + 6, y + 6, x + CELL - 6, y + CELL - 6, WHITE);
						DrawLine(x + CELL - 6, y + 6, x + 6, y + CELL - 6, WHITE);
					}
					else {
						DrawRectangle(x, y, CELL, CELL, Fade(YELLOW, 0.25f));
					}
				}
			}
		}
		int cx = BOARD_X + bomb_c * CELL + CELL / 2;
		int cy = BOARD_Y + bomb_r * CELL + CELL / 2;
		bool valid = (grid[bomb_r][bomb_c] == 0) && !(piece_active && piece_at(bomb_r, bomb_c, cur_r, cur_c));
		DrawCircle(cx, cy, 11, BLACK);
		DrawCircleLines(cx, cy, 11, valid ? LIME : RED);
		DrawLine(cx + 6, cy - 8, cx + 11, cy - 14, ORANGE);
		DrawRectangleLines(BOARD_X + (bomb_c - 1) * CELL, BOARD_Y + (bomb_r - 1) * CELL, 3 * CELL, 3 * CELL, ORANGE);
	}

	DrawText("NEXT", PANEL_X, BOARD_Y - 6, 22, WHITE);
	DrawRectangle(PANEL_X, BOARD_Y + 24, 108, 108, panel_color);
	draw_shape(next_block, PANEL_X + 6, BOARD_Y + 30, 24);

	int y = 215;
	DrawText(TextFormat("HIGHEST LINE: %d", highest_line()), PANEL_X, y, 20, WHITE);
	DrawText(TextFormat("SCORE: %d", score), PANEL_X, y + 38, 24, GOLD);
	DrawText(TextFormat("HIGH SCORE: %d", high_score()), PANEL_X, y + 76, 20, WHITE);
	DrawText(TextFormat("MULTIPLIER: x%.1f", current_multiplier()), PANEL_X, y + 114, 20, WHITE);
	int t = time_elapsed();
	DrawText(TextFormat("TIME: %d:%02d", t / 60, t % 60), PANEL_X, y + 152, 20, WHITE);
	DrawText(TextFormat("SPEED: %.1f blocks/sec", current_speed()), PANEL_X, y + 190, 20, WHITE);
	DrawText(TextFormat("BOMBS: %d", bombs), PANEL_X, y + 228, 20, ORANGE);

	if (fire_active()) {
		draw_flame(PANEL_X + 16, y + 272, 1.0f);
		DrawText(TextFormat("ON FIRE! x%d", combo), PANEL_X + 40, y + 262, 24, ORANGE);
	}

	if (danger && ((int)(GetTime() * 3)) % 2 == 0) {
		DrawText("DANGER!", PANEL_X, y + 296, 32, RED);
	}

	draw_joke_panel(PANEL_X, BOARD_Y + bh - 102, 390, 102);

	if (mode == 2) {
		DrawText("PLACE BOMB", CONTROLS_X, BOARD_Y - 6, 22, WHITE);
		DrawText("Move: mouse, WASD", CONTROLS_X, BOARD_Y + 30, 16, LIGHTGRAY);
		DrawText("or arrow keys", CONTROLS_X, BOARD_Y + 50, 16, LIGHTGRAY);
		DrawText("Place: click / Enter", CONTROLS_X, BOARD_Y + 80, 16, LIGHTGRAY);
		DrawText("Cancel: Esc", CONTROLS_X, BOARD_Y + 110, 16, LIGHTGRAY);
		DrawText("Red cells will be", CONTROLS_X, BOARD_Y + 150, 16, GOLD);
		DrawText("destroyed.", CONTROLS_X, BOARD_Y + 170, 16, GOLD);
		DrawText(bomb_message.c_str(), CONTROLS_X, BOARD_Y + 210, 16, RED);
	}
	else {
		DrawText("CONTROLS", CONTROLS_X, BOARD_Y - 6, 22, WHITE);
		draw_control(BOARD_Y + 30, "A / Left", "Left");
		draw_control(BOARD_Y + 56, "D / Right", "Right");
		draw_control(BOARD_Y + 82, "E / Up", "Rotate CW");
		draw_control(BOARD_Y + 108, "W", "Rotate CCW");
		draw_control(BOARD_Y + 134, "S / Down", "Soft drop");
		draw_control(BOARD_Y + 160, "Space", "Hard drop");
		draw_control(BOARD_Y + 186, "B", "Use bomb");
		draw_control(BOARD_Y + 212, "P / Esc", "Pause");
		draw_control(BOARD_Y + 238, "Tab", "Shop");
	}

	if (mode == 1) {
		DrawRectangle(0, 0, WIN_W, WIN_H, Fade(BLACK, 0.65f));
	}
}

void screen_menu() {
	draw_centered("T E T R I S", WIN_W / 2, 120, 64, GOLD);

	bool play = button("1. Play", WIN_W / 2 - 130, 260, 260, 50);
	bool board = button("2. Leaderboard", WIN_W / 2 - 130, 330, 260, 50);
	bool controls = button("3. Controls", WIN_W / 2 - 130, 400, 260, 50);
	bool quit = button("4. Exit", WIN_W / 2 - 130, 470, 260, 50);

	if (jokes_file.empty()) {
		draw_centered("Joker.txt not found", WIN_W / 2, 640, 18, RED);
	}
	else {
		draw_centered(TextFormat("%d jokes loaded from %s", usable_jokes(), jokes_file.c_str()), WIN_W / 2, 640, 18, GRAY);
	}

	if (IsKeyPressed(KEY_ONE)) play = true;
	if (IsKeyPressed(KEY_TWO)) board = true;
	if (IsKeyPressed(KEY_THREE)) controls = true;
	if (IsKeyPressed(KEY_FOUR) || IsKeyPressed(KEY_ESCAPE)) quit = true;

	if (play) {
		start_new_game();
	}
	else if (board) {
		screen = SCREEN_LEADERBOARD;
	}
	else if (controls) {
		screen = SCREEN_CONTROLS;
	}
	else if (quit) {
		running = false;
	}
}

void screen_pause() {
	draw_centered("PAUSED", WIN_W / 2, 170, 56, WHITE);

	bool resume = button("1. Resume", WIN_W / 2 - 130, 280, 260, 50);
	bool shop = button("2. Shop", WIN_W / 2 - 130, 350, 260, 50);
	bool quit = button("3. Quit", WIN_W / 2 - 130, 420, 260, 50);

	if (IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_P)) resume = true;
	if (IsKeyPressed(KEY_TWO)) shop = true;
	if (IsKeyPressed(KEY_THREE)) quit = true;

	if (resume) {
		screen = SCREEN_PLAYING;
	}
	else if (shop) {
		shop_message = "";
		shop_from_game = false;
		screen = SCREEN_SHOP;
	}
	else if (quit) {
		quit_early = true;
		end_game("YOU QUIT");
	}
}

void screen_shop() {
	draw_centered("SHOP", WIN_W / 2, 90, 52, GOLD);
	draw_centered(TextFormat("Your points: %d      Bombs: %d", score, bombs), WIN_W / 2, 170, 24, WHITE);

	bool block = button(TextFormat("1. Buy Block  (%d pts)", block_cost), WIN_W / 2 - 170, 260, 340, 50);
	bool bomb = button(TextFormat("2. Buy Bomb  (%d pts)", bomb_cost), WIN_W / 2 - 170, 330, 340, 50);
	bool back = button("3. Back", WIN_W / 2 - 170, 400, 340, 50);

	if (IsKeyPressed(KEY_ONE)) block = true;
	if (IsKeyPressed(KEY_TWO)) bomb = true;
	if (IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_ESCAPE)) back = true;

	draw_centered(shop_message.c_str(), WIN_W / 2, 480, 22, LIME);

	draw_joke(WIN_W / 2 - 250, 540, 500, 102);

	if (block) {
		if (score < block_cost) {
			shop_message = "Not enough points.";
			show_joke(JOKE_NOT_ENOUGH);
		}
		else {
			shop_message = "";
			screen = SCREEN_BUY_BLOCK;
		}
	}
	else if (bomb) {
		if (!pay(score, bomb_cost)) {
			shop_message = "Not enough points.";
			show_joke(JOKE_NOT_ENOUGH);
		}
		else {
			bombs++;
			shop_message = TextFormat("Bomb added! You now have %d.", bombs);
			play_sfx(SND_BUY);
			show_joke(JOKE_BUY_BOMB);
		}
	}
	else if (back) {
		screen = shop_from_game ? SCREEN_PLAYING : SCREEN_PAUSE;
	}
}

void screen_buy_block() {
	draw_centered("BUY BLOCK", WIN_W / 2, 70, 48, GOLD);
	draw_centered(TextFormat("Pick the next block (%d pts). Esc to cancel.", block_cost), WIN_W / 2, 140, 22, WHITE);

	char letters[] = "IOTSZJL";
	int picked = 0;

	for (int t = 1; t <= 7; t++) {
		int x = 30 + (t - 1) * 104;
		int y = 230;
		Rectangle r = { (float)x, (float)y, 96.0f, 150.0f };
		bool hover = CheckCollisionPointRec(GetMousePosition(), r);

		DrawRectangleRec(r, hover ? Color{ 80, 80, 120, 255 } : panel_color);
		DrawRectangleLinesEx(r, 2, hover ? WHITE : GRAY);
		draw_shape(t, x + 8, y + 18, 20);
		draw_centered(TextFormat("%d (%c)", t, letters[t - 1]), x + 48, y + 115, 20, WHITE);

		if (hover && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
			picked = t;
		}
		if (IsKeyPressed(KEY_ONE + (t - 1))) {
			picked = t;
		}
	}

	if (picked > 0 && pay(score, block_cost)) {
		next_block = picked;
		shop_message = "Done! That block will appear next.";
		play_sfx(SND_BUY);
		show_joke(JOKE_BUY_BLOCK);
		screen = SCREEN_SHOP;
	}
	else if (IsKeyPressed(KEY_ESCAPE)) {
		shop_message = "";
		screen = SCREEN_SHOP;
	}
}

void screen_name(float dt) {
	draw_centered(end_title.c_str(), WIN_W / 2, 110, 56, RED);
	draw_centered(TextFormat("Score: %d", score), WIN_W / 2, 200, 32, GOLD);
	draw_centered("Enter your name:", WIN_W / 2, 280, 26, WHITE);

	if (name_delay > 0) {
		name_delay -= dt;
		while (GetCharPressed() > 0) {
		}
	}
	else {
		int ch = GetCharPressed();
		while (ch > 0) {
			if (ch >= 32 && ch <= 125 && name_len < 15) {
				name_buf[name_len] = (char)ch;
				name_len++;
				name_buf[name_len] = '\0';
			}
			ch = GetCharPressed();
		}
		if (key_repeat(7, KEY_BACKSPACE, KEY_BACKSPACE, dt) && name_len > 0) {
			name_len--;
			name_buf[name_len] = '\0';
		}
	}

	DrawRectangle(WIN_W / 2 - 200, 330, 400, 50, panel_color);
	DrawRectangleLines(WIN_W / 2 - 200, 330, 400, 50, WHITE);
	DrawText(name_buf, WIN_W / 2 - 190, 342, 28, WHITE);
	if (((int)(GetTime() * 2)) % 2 == 0) {
		DrawText("_", WIN_W / 2 - 190 + MeasureText(name_buf, 28), 342, 28, GOLD);
	}

	draw_centered("Press Enter to save (leave empty for \"Player\")", WIN_W / 2, 400, 18, LIGHTGRAY);

	if (name_delay <= 0 && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER))) {
		addtoleaderboard(clean_name(name_buf), score);
		save_leaderboard();
		screen = SCREEN_END;
	}
}

void screen_end() {
	draw_centered(end_title.c_str(), WIN_W / 2, 30, 48, RED);
	draw_centered(TextFormat("Score: %d", score), WIN_W / 2, 90, 28, GOLD);
	draw_centered("LEADERBOARD", WIN_W / 2, 140, 26, WHITE);
	draw_leaderboard(WIN_W / 2, 190);

	bool again = button("R: Play again", WIN_W / 2 - 280, 600, 260, 50);
	bool menu = button("M: Main menu", WIN_W / 2 + 20, 600, 260, 50);

	if (IsKeyPressed(KEY_R)) again = true;
	if (IsKeyPressed(KEY_M) || IsKeyPressed(KEY_ESCAPE)) menu = true;

	if (again) {
		start_new_game();
	}
	else if (menu) {
		screen = SCREEN_MENU;
	}
}

void screen_leaderboard() {
	draw_centered("LEADERBOARD", WIN_W / 2, 50, 48, GOLD);
	draw_leaderboard(WIN_W / 2, 150);

	bool back = button("Back", WIN_W / 2 - 100, 560, 200, 50);
	if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER)) back = true;
	if (back) {
		screen = SCREEN_MENU;
	}
}

void screen_controls() {
	draw_centered("CONTROLS", WIN_W / 2, 60, 48, GOLD);

	int x = WIN_W / 2 - 230;
	int y = 170;
	DrawText("P / Esc", x, y, 24, GOLD);              DrawText("Pause", x + 220, y, 24, WHITE);
	DrawText("A / Left arrow", x, y + 40, 24, GOLD);  DrawText("Move left", x + 220, y + 40, 24, WHITE);
	DrawText("D / Right arrow", x, y + 80, 24, GOLD); DrawText("Move right", x + 220, y + 80, 24, WHITE);
	DrawText("E / Up arrow", x, y + 120, 24, GOLD);   DrawText("Rotate clockwise", x + 220, y + 120, 24, WHITE);
	DrawText("W", x, y + 160, 24, GOLD);              DrawText("Rotate counter-clockwise", x + 220, y + 160, 24, WHITE);
	DrawText("S / Down arrow", x, y + 200, 24, GOLD); DrawText("Soft drop", x + 220, y + 200, 24, WHITE);
	DrawText("Space", x, y + 240, 24, GOLD);          DrawText("Hard drop", x + 220, y + 240, 24, WHITE);
	DrawText("B", x, y + 280, 24, GOLD);              DrawText("Place a bomb", x + 220, y + 280, 24, WHITE);
	DrawText("Tab", x, y + 320, 24, GOLD);            DrawText("Open the shop", x + 220, y + 320, 24, WHITE);

	draw_centered("The outline shows where the piece will land.", WIN_W / 2, 525, 20, LIGHTGRAY);

	bool back = button("Back", WIN_W / 2 - 100, 560, 200, 50);
	if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER)) back = true;
	if (back) {
		screen = SCREEN_MENU;
	}
}

int main() {
	init_shapes();
	load_leaderboard();
	load_jokes();

	InitWindow(WIN_W, WIN_H, "Tetris");
	init_sounds();
	SetTargetFPS(60);
	SetExitKey(KEY_NULL);

	while (running && !WindowShouldClose()) {
		float dt = GetFrameTime();

		int active = screen;

		if (active == SCREEN_PLAYING) {
			update_playing(dt);
		}
		else if (active == SCREEN_BOMB) {
			update_bomb(dt);
		}

		BeginDrawing();
		ClearBackground(bg_color);

		switch (active) {
		case SCREEN_MENU:
			screen_menu();
			break;
		case SCREEN_PLAYING:
			draw_game(0);
			break;
		case SCREEN_BOMB:
			draw_game(2);
			break;
		case SCREEN_PAUSE:
			draw_game(1);
			screen_pause();
			break;
		case SCREEN_SHOP:
			screen_shop();
			break;
		case SCREEN_BUY_BLOCK:
			screen_buy_block();
			break;
		case SCREEN_NAME:
			screen_name(dt);
			break;
		case SCREEN_END:
			screen_end();
			break;
		case SCREEN_LEADERBOARD:
			screen_leaderboard();
			break;
		case SCREEN_CONTROLS:
			screen_controls();
			break;
		}

		EndDrawing();
	}

	close_sounds();
	CloseWindow();
	return 0;
}
