#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1
#endif
#include "processing.h"
#include "libraries/io.h"
#include "libraries/serial.h"
#include "libraries/net.h"
#include "libraries/osc.h"
#include "libraries/video.h"
#include "libraries/arduino.h"
#include "libraries/midi.h"
#include "libraries/geomerative.h"
#include "libraries/xml.h"
#include "libraries/minim.h"

typedef PdeRecorder Recorder;
#define Recorder_ctor PdeRecorder_ctor
typedef struct _Pde_Bot Bot;

struct _Pde_Bot {
  float x;
  float y;
  float vx;
  float vy;
  float px;
  float py;
  float ax;
  float ay;
  float tx;
  float ty;
  float log_speed;
  float speed_mul;
  float maxspeed;
  float minspeed;
  int n_patrons;
  int p1;
  int p2;
  int p3;
  float pw1;
  float pw2;
  float pw3;
  float p_coh;
  float p_ali;
  float p_sep;
  float p_spd;
  float p_log;
  float p_swirl;
};

Bot Bot_ctor(float X, float Y, float VX, float VY);
void Bot_steer(Bot *self, float dx, float dy, float weight);
void Bot_clampForce(Bot *self);
void Bot_update(Bot *self);

extern int BOTS;
extern int CLUSTERS;
extern int TOTAL_FRAMES;
extern int FPS;
extern float NB_RADIUS;
extern float SEP_RADIUS;
extern float W_SEP;
extern float W_ALI;
extern float W_COH;
extern float W_SEEK;
extern float W_MID;
extern float FORCE_MAX;
extern float SPEED_MAX;
extern float SPEED_MIN;
extern float MARGIN;
extern float LOG_SPEED;
extern bool RENDER;
extern const char * FRAMES_DIR;
extern const char * GRID_FILE;
extern float W_GRID;
extern float GACC;
extern float GVEL;
extern float GPOS;
extern float grid_drift_mhz;
extern float grid_g;
extern float grid_raw_mhz;
extern float grid_dev;
extern float grid_delta;
extern float grid_speed_mul;
extern float orbit_phase;
extern bool save_one;
extern int BG_FADE;
extern float STEER_MIN;
extern float STEER_MAX;
extern float nb_radius;
extern float grid_base_mhz;
extern float grid_flux_norm;
extern const char * LAGRANGE_FILE;
extern int N_PLANETS;
extern float lag_x;
extern float lag_y;
extern float lag_r;
extern float lag_orbit_rad;
extern float lag_speed;
extern float * planet_ang;
extern float * planet_amp;
extern const char * WIND_FILE;
extern float W_WIND;
extern float wind_kmh;
extern float wind_gusts_kmh;
extern float wind_dir_deg;
extern float wind_vx;
extern float wind_vy;
extern float wind_strength;
extern float wind_gust_amp;
extern const char * file;
extern int p;
extern int p;
extern int p;
extern int p;
extern int p;
extern int p;
extern Bot * bots;
extern int frame_no;
extern int i;
extern int j;

float read_grid_drift_mhz(const char * file );
void read_lagrange(const char * file );
void read_wind(const char * file );
float planet_coh(int p );
float planet_ali(int p );
float planet_sep(int p );
float planet_spd(int p );
float planet_log(int p );
float planet_swirl(int p );
bool shares_patron(int i ,int j );

#line 15 "sketch.pde"
int BOTS = 512;
#line 16 "sketch.pde"
int CLUSTERS = 4;
#line 17 "sketch.pde"
int TOTAL_FRAMES = 3600;
#line 18 "sketch.pde"
int FPS = 24;
#line 20 "sketch.pde"
float NB_RADIUS = 46.0;
#line 21 "sketch.pde"
float SEP_RADIUS = 4.0;
#line 22 "sketch.pde"
float W_SEP = 11.0;
#line 23 "sketch.pde"
float W_ALI = 0.9;
#line 24 "sketch.pde"
float W_COH = 2.4;
#line 25 "sketch.pde"
float W_SEEK = 0.95;
#line 26 "sketch.pde"
float W_MID = 0.45;
#line 27 "sketch.pde"
float FORCE_MAX = 0.10;
#line 28 "sketch.pde"
float SPEED_MAX = 2.1;
#line 29 "sketch.pde"
float SPEED_MIN = 0.55;
#line 30 "sketch.pde"
float MARGIN = 18.0;
#line 31 "sketch.pde"
float LOG_SPEED = 16.0;
#line 32 "sketch.pde"
bool RENDER = false;
#line 36 "sketch.pde"
const char *FRAMES_DIR = "/tmp/opencode/flock_live2_frames";
#line 37 "sketch.pde"
const char *GRID_FILE = "/dev/shm/grid50.json";
#line 38 "sketch.pde"
float W_GRID = 0.4;
#line 39 "sketch.pde"
float GACC = 0.4;
#line 40 "sketch.pde"
float GVEL = 0.3;
#line 41 "sketch.pde"
float GPOS = 1.5;
#line 42 "sketch.pde"
float grid_drift_mhz = 0.0;
#line 43 "sketch.pde"
float grid_g = 0.0;
#line 44 "sketch.pde"
float grid_raw_mhz = 0.0;
#line 45 "sketch.pde"
float grid_dev = 0.0;
#line 46 "sketch.pde"
float grid_delta = 0.0;
#line 47 "sketch.pde"
float grid_speed_mul = 1.0;
#line 48 "sketch.pde"
float orbit_phase = 0.0;
#line 49 "sketch.pde"
bool save_one = false;
#line 50 "sketch.pde"
int BG_FADE = 6;
#line 51 "sketch.pde"
float STEER_MIN = 5.0;
#line 52 "sketch.pde"
float STEER_MAX = 500.0;
#line 53 "sketch.pde"
float nb_radius = 46.0;
#line 54 "sketch.pde"
float grid_base_mhz = 0.0;
#line 55 "sketch.pde"
float grid_flux_norm = 0.0;
#line 56 "sketch.pde"
const char *LAGRANGE_FILE = "/dev/shm/drkota_clock_status.json";
#line 57 "sketch.pde"
int N_PLANETS = 6;
#line 58 "sketch.pde"
float lag_x = 0.0;
#line 59 "sketch.pde"
float lag_y = 0.0;
#line 60 "sketch.pde"
float lag_r = 45.0;
#line 61 "sketch.pde"
float lag_orbit_rad = 0.0;
#line 62 "sketch.pde"
float lag_speed = 1.0;
#line 63 "sketch.pde"
float *planet_ang;
#line 64 "sketch.pde"
float *planet_amp;
#line 65 "sketch.pde"
const char *WIND_FILE = "/mnt/data/drkota_weather.json";
#line 66 "sketch.pde"
float W_WIND = 1.15;
#line 67 "sketch.pde"
float wind_kmh = 5.4;
#line 68 "sketch.pde"
float wind_gusts_kmh = 10.0;
#line 69 "sketch.pde"
float wind_dir_deg = 180.0;
#line 70 "sketch.pde"
float wind_vx = 0.0;
#line 71 "sketch.pde"
float wind_vy = - 1.0;
#line 72 "sketch.pde"
float wind_strength = 0.4;
#line 73 "sketch.pde"
float wind_gust_amp = 0.3;
#line 76 "sketch.pde"
float read_grid_drift_mhz( const char *file){
#line 77 "sketch.pde"
{ 
#line 78 "sketch.pde"
JSONObject g = loadJSONObject( file);
#line 79 "sketch.pde"
if( g == NULL) return grid_raw_mhz;
#line 80 "sketch.pde"
return JSONObject_getFloat(g,  "drift_mhz", grid_raw_mhz);
#line 81 "sketch.pde"
}
#line 84 "sketch.pde"
} 
#line 87 "sketch.pde"
void read_lagrange( const char *file){ 
#line 88 "sketch.pde"
JSONObject j = NULL;
#line 89 "sketch.pde"
{ 
#line 90 "sketch.pde"
j = loadJSONObject( file);
#line 91 "sketch.pde"
} 
#line 94 "sketch.pde"
if( j == NULL) return;
#line 96 "sketch.pde"
float pct = JSONObject_getFloat(j,  "orbit_progress_pct", 0.0);
#line 97 "sketch.pde"
lag_orbit_rad = pct * 0.01 * 2.0f * PI;
#line 98 "sketch.pde"
float sp = JSONObject_getFloat(j,  "speed_multiplier", 1.0);
#line 99 "sketch.pde"
if( sp > 0.05) lag_speed += ( sp - lag_speed) / 8.0;
#line 101 "sketch.pde"
JSONObject pos = JSONObject_getJSONObject(j,  "pos_mm");
#line 102 "sketch.pde"
if( pos != NULL){ 
#line 103 "sketch.pde"
float rx = JSONObject_getFloat(pos,  "x", lag_x);
#line 104 "sketch.pde"
float ry = JSONObject_getFloat(pos,  "y", lag_y);
#line 105 "sketch.pde"
float rr = JSONObject_getFloat(pos,  "r", lag_r);
#line 106 "sketch.pde"
lag_x += ( rx - lag_x) / 10.0;
#line 107 "sketch.pde"
lag_y += ( ry - lag_y) / 10.0;
#line 108 "sketch.pde"
lag_r += ( rr - lag_r) / 10.0;
#line 109 "sketch.pde"
} 
#line 111 "sketch.pde"
JSONObject pl = JSONObject_getJSONObject(j,  "planets");
#line 112 "sketch.pde"
if( pl != NULL){ 
#line 113 "sketch.pde"
JSONObject p0 = JSONObject_getJSONObject(pl,  "Jupiter");
#line 114 "sketch.pde"
if( p0 != NULL) planet_ang[ 0] = radians( JSONObject_getFloat(p0,  "l4_deg", 0.0));
#line 115 "sketch.pde"
JSONObject p1 = JSONObject_getJSONObject(pl,  "Saturn");
#line 116 "sketch.pde"
if( p1 != NULL) planet_ang[ 1] = radians( JSONObject_getFloat(p1,  "l4_deg", 60.0));
#line 117 "sketch.pde"
JSONObject p2 = JSONObject_getJSONObject(pl,  "Earth");
#line 118 "sketch.pde"
if( p2 != NULL) planet_ang[ 2] = radians( JSONObject_getFloat(p2,  "l4_deg", 120.0));
#line 119 "sketch.pde"
JSONObject p3 = JSONObject_getJSONObject(pl,  "Venus");
#line 120 "sketch.pde"
if( p3 != NULL) planet_ang[ 3] = radians( JSONObject_getFloat(p3,  "l4_deg", 180.0));
#line 121 "sketch.pde"
JSONObject p4 = JSONObject_getJSONObject(pl,  "Mars");
#line 122 "sketch.pde"
if( p4 != NULL) planet_ang[ 4] = radians( JSONObject_getFloat(p4,  "l4_deg", 240.0));
#line 123 "sketch.pde"
JSONObject p5 = JSONObject_getJSONObject(pl,  "Mercury");
#line 124 "sketch.pde"
if( p5 != NULL) planet_ang[ 5] = radians( JSONObject_getFloat(p5,  "l4_deg", 300.0));
#line 125 "sketch.pde"
} 
#line 127 "sketch.pde"
JSONObject fs = JSONObject_getJSONObject(j,  "fourier_synthesis");
#line 128 "sketch.pde"
if( fs != NULL){ 
#line 129 "sketch.pde"
JSONObject f0 = JSONObject_getJSONObject(fs,  "Jupiter");
#line 130 "sketch.pde"
if( f0 != NULL) planet_amp[ 0] = JSONObject_getFloat(f0,  "val_mm", 0.0);
#line 131 "sketch.pde"
JSONObject f1 = JSONObject_getJSONObject(fs,  "Saturn");
#line 132 "sketch.pde"
if( f1 != NULL) planet_amp[ 1] = JSONObject_getFloat(f1,  "val_mm", 0.0);
#line 133 "sketch.pde"
JSONObject f2 = JSONObject_getJSONObject(fs,  "Earth");
#line 134 "sketch.pde"
if( f2 != NULL) planet_amp[ 2] = JSONObject_getFloat(f2,  "val_mm", 0.0);
#line 135 "sketch.pde"
JSONObject f3 = JSONObject_getJSONObject(fs,  "Venus");
#line 136 "sketch.pde"
if( f3 != NULL) planet_amp[ 3] = JSONObject_getFloat(f3,  "val_mm", 0.0);
#line 137 "sketch.pde"
JSONObject f4 = JSONObject_getJSONObject(fs,  "Mars");
#line 138 "sketch.pde"
if( f4 != NULL) planet_amp[ 4] = JSONObject_getFloat(f4,  "val_mm", 0.0);
#line 139 "sketch.pde"
JSONObject f5 = JSONObject_getJSONObject(fs,  "Mercury");
#line 140 "sketch.pde"
if( f5 != NULL) planet_amp[ 5] = JSONObject_getFloat(f5,  "val_mm", 0.0);
#line 141 "sketch.pde"
}
#line 142 "sketch.pde"
} 
#line 145 "sketch.pde"
void read_wind( const char *file){ 
#line 146 "sketch.pde"
JSONObject w = NULL;
#line 147 "sketch.pde"
{ 
#line 148 "sketch.pde"
w = loadJSONObject( file);
#line 149 "sketch.pde"
} 
#line 152 "sketch.pde"
if( w == NULL){
#line 153 "sketch.pde"
{ 
#line 154 "sketch.pde"
JSONObject lj = loadJSONObject( LAGRANGE_FILE);
#line 155 "sketch.pde"
if( lj != NULL) w = JSONObject_getJSONObject(lj,  "weather");
#line 156 "sketch.pde"
}
#line 159 "sketch.pde"
} 
#line 160 "sketch.pde"
if( w == NULL) return;
#line 162 "sketch.pde"
float rk = JSONObject_getFloat(w,  "wind_kmh", wind_kmh);
#line 163 "sketch.pde"
float rd = JSONObject_getFloat(w,  "wind_dir_deg", wind_dir_deg);
#line 164 "sketch.pde"
float rg = JSONObject_getFloat(w,  "wind_gusts_kmh", rk * 1.4);
#line 165 "sketch.pde"
wind_kmh += ( rk - wind_kmh) / 6.0;
#line 166 "sketch.pde"
wind_gusts_kmh += ( rg - wind_gusts_kmh) / 6.0;
#line 167 "sketch.pde"
wind_dir_deg = rd;
#line 169 "sketch.pde"
float to_rad = radians( rd + 180.0);
#line 170 "sketch.pde"
float twx = sin( to_rad);
#line 171 "sketch.pde"
float twy = - cos( to_rad);
#line 172 "sketch.pde"
wind_vx += ( twx - wind_vx) / 8.0;
#line 173 "sketch.pde"
wind_vy += ( twy - wind_vy) / 8.0;
#line 174 "sketch.pde"
float wl = sqrt( wind_vx * wind_vx + wind_vy * wind_vy);
#line 175 "sketch.pde"
if( wl > 0.0001){ wind_vx /= wl;
wind_vy /= wl;
} 
#line 176 "sketch.pde"
float t_str = constrain( 0.20 + 0.90 * log( 1.0 + max( 0.0, wind_kmh) / 6.0), 0.12, 2.2);
#line 177 "sketch.pde"
float t_gst = constrain( max( 0.0, wind_gusts_kmh - wind_kmh) / 14.0, 0.08, 1.5);
#line 178 "sketch.pde"
wind_strength += ( t_str - wind_strength) / 8.0;
#line 179 "sketch.pde"
wind_gust_amp += ( t_gst - wind_gust_amp) / 8.0;
#line 180 "sketch.pde"
} 
#line 183 "sketch.pde"
float planet_coh( int p){ 
#line 184 "sketch.pde"
if( p == 0) return 1.60;
#line 185 "sketch.pde"
if( p == 1) return 1.10;
#line 186 "sketch.pde"
if( p == 2) return 1.20;
#line 187 "sketch.pde"
if( p == 3) return 1.50;
#line 188 "sketch.pde"
if( p == 4) return 0.75;
#line 189 "sketch.pde"
return 0.85;
#line 190 "sketch.pde"
} 
#line 191 "sketch.pde"
float planet_ali( int p){ 
#line 192 "sketch.pde"
if( p == 0) return 1.00;
#line 193 "sketch.pde"
if( p == 1) return 1.70;
#line 194 "sketch.pde"
if( p == 2) return 1.10;
#line 195 "sketch.pde"
if( p == 3) return 1.20;
#line 196 "sketch.pde"
if( p == 4) return 0.90;
#line 197 "sketch.pde"
return 0.80;
#line 198 "sketch.pde"
} 
#line 199 "sketch.pde"
float planet_sep( int p){ 
#line 200 "sketch.pde"
if( p == 0) return 0.70;
#line 201 "sketch.pde"
if( p == 1) return 1.10;
#line 202 "sketch.pde"
if( p == 2) return 1.00;
#line 203 "sketch.pde"
if( p == 3) return 0.65;
#line 204 "sketch.pde"
if( p == 4) return 1.65;
#line 205 "sketch.pde"
return 1.25;
#line 206 "sketch.pde"
} 
#line 207 "sketch.pde"
float planet_spd( int p){ 
#line 208 "sketch.pde"
if( p == 0) return 0.85;
#line 209 "sketch.pde"
if( p == 1) return 0.95;
#line 210 "sketch.pde"
if( p == 2) return 1.00;
#line 211 "sketch.pde"
if( p == 3) return 1.05;
#line 212 "sketch.pde"
if( p == 4) return 1.45;
#line 213 "sketch.pde"
return 1.60;
#line 214 "sketch.pde"
} 
#line 215 "sketch.pde"
float planet_log( int p){ 
#line 216 "sketch.pde"
if( p == 0) return 1.50;
#line 217 "sketch.pde"
if( p == 1) return 1.30;
#line 218 "sketch.pde"
if( p == 2) return 1.00;
#line 219 "sketch.pde"
if( p == 3) return 1.20;
#line 220 "sketch.pde"
if( p == 4) return 0.65;
#line 221 "sketch.pde"
return 0.50;
#line 222 "sketch.pde"
} 
#line 223 "sketch.pde"
float planet_swirl( int p){ 
#line 224 "sketch.pde"
if( p == 0) return 0.20;
#line 225 "sketch.pde"
if( p == 1) return 0.55;
#line 226 "sketch.pde"
if( p == 2) return 0.25;
#line 227 "sketch.pde"
if( p == 3) return 0.75;
#line 228 "sketch.pde"
if( p == 4) return - 0.45;
#line 229 "sketch.pde"
return - 0.75;
#line 230 "sketch.pde"
} 
#line 232 "sketch.pde"
Bot *bots;
#line 233 "sketch.pde"
int frame_no = 0;
#line 235 "sketch.pde"
bool shares_patron( int i, int j){ 
#line 236 "sketch.pde"
int a1 = bots[ i].p1;
#line 237 "sketch.pde"
int a2 = ( bots[ i].n_patrons >= 2)? bots[ i].p2: - 1;
#line 238 "sketch.pde"
int a3 = ( bots[ i].n_patrons >= 3)? bots[ i].p3: - 1;
#line 239 "sketch.pde"
int b1 = bots[ j].p1;
#line 240 "sketch.pde"
int b2 = ( bots[ j].n_patrons >= 2)? bots[ j].p2: - 2;
#line 241 "sketch.pde"
int b3 = ( bots[ j].n_patrons >= 3)? bots[ j].p3: - 3;
#line 242 "sketch.pde"
if( a1 == b1 || a1 == b2 || a1 == b3) return true;
#line 243 "sketch.pde"
if( a2 >= 0 && ( a2 == b1 || a2 == b2 || a2 == b3)) return true;
#line 244 "sketch.pde"
if( a3 >= 0 && ( a3 == b1 || a3 == b2 || a3 == b3)) return true;
#line 245 "sketch.pde"
return false;
#line 246 "sketch.pde"
} 
#line 337 "sketch.pde"
void setup(void){ 
#line 338 "sketch.pde"
size_converted(932, 576);
#line 339 "sketch.pde"
set_frame_rate(FPS);
#line 340 "sketch.pde"
randomSeed( 36);
#line 341 "sketch.pde"
background( 255);
#line 342 "sketch.pde"
noFill();
#line 343 "sketch.pde"
strokeWeight( 0.5);
#line 345 "sketch.pde"
for( int c = 0;
c < N_PLANETS;
c ++ ){ 
#line 346 "sketch.pde"
planet_ang[ c] = 2.0f * PI * c / N_PLANETS;
#line 347 "sketch.pde"
planet_amp[ c] = 1.0;
#line 348 "sketch.pde"
} 
#line 349 "sketch.pde"
read_lagrange( LAGRANGE_FILE);
#line 350 "sketch.pde"
read_wind( WIND_FILE);
#line 352 "sketch.pde"
bots = (Bot *)_pde_array_new(BOTS, sizeof(Bot));
#line 353 "sketch.pde"
for( int i = 0;
i < BOTS;
i ++ ){ 
#line 354 "sketch.pde"
float X = random( MARGIN, width - MARGIN);
#line 355 "sketch.pde"
float Y = random( MARGIN, height - MARGIN);
#line 356 "sketch.pde"
float a = random( 0.0, 2.0f * PI);
#line 357 "sketch.pde"
float s = random( SPEED_MIN, SPEED_MAX);
#line 358 "sketch.pde"
bots[ i] = Bot_ctor( X, Y, cos( a) * s, sin( a) * s);
#line 359 "sketch.pde"
bots[ i].speed_mul = random( 0.5, 1.5);
#line 361 "sketch.pde"
float rpat = random( 1.0);
#line 362 "sketch.pde"
int np = 2;
#line 363 "sketch.pde"
if( rpat < 0.25) np = 1;
#line 364 "sketch.pde"
else if( rpat > 0.70) np = 3;
#line 365 "sketch.pde"
int q1 = pmod( i, N_PLANETS);
#line 366 "sketch.pde"
int q2 = pmod(( q1 + 1 + ( int) random( 5)), N_PLANETS);
#line 367 "sketch.pde"
int q3 = pmod(( q2 + 1 + ( int) random( 4)), N_PLANETS);
#line 368 "sketch.pde"
float w1 = random( 0.35, 1.0);
#line 369 "sketch.pde"
float w2 = ( np >= 2)? random( 0.25, 0.9): 0.0;
#line 370 "sketch.pde"
float w3 = ( np >= 3)? random( 0.15, 0.7): 0.0;
#line 371 "sketch.pde"
float ws = w1 + w2 + w3;
#line 372 "sketch.pde"
w1 /= ws;
w2 /= ws;
w3 /= ws;
#line 374 "sketch.pde"
bots[ i].n_patrons = np;
#line 375 "sketch.pde"
bots[ i].p1 = q1;
bots[ i].p2 = q2;
bots[ i].p3 = q3;
#line 376 "sketch.pde"
bots[ i].pw1 = w1;
bots[ i].pw2 = w2;
bots[ i].pw3 = w3;
#line 377 "sketch.pde"
bots[ i].p_coh = w1 * planet_coh( q1) + w2 * planet_coh( q2) + w3 * planet_coh( q3);
#line 378 "sketch.pde"
bots[ i].p_ali = w1 * planet_ali( q1) + w2 * planet_ali( q2) + w3 * planet_ali( q3);
#line 379 "sketch.pde"
bots[ i].p_sep = w1 * planet_sep( q1) + w2 * planet_sep( q2) + w3 * planet_sep( q3);
#line 380 "sketch.pde"
bots[ i].p_spd = w1 * planet_spd( q1) + w2 * planet_spd( q2) + w3 * planet_spd( q3);
#line 381 "sketch.pde"
bots[ i].p_log = w1 * planet_log( q1) + w2 * planet_log( q2) + w3 * planet_log( q3);
#line 382 "sketch.pde"
bots[ i].p_swirl = w1 * planet_swirl( q1) + w2 * planet_swirl( q2) + w3 * planet_swirl( q3);
#line 384 "sketch.pde"
bots[ i].maxspeed = SPEED_MAX * bots[ i].speed_mul * bots[ i].p_spd;
#line 385 "sketch.pde"
bots[ i].minspeed = SPEED_MIN * bots[ i].speed_mul * bots[ i].p_spd;
#line 386 "sketch.pde"
bots[ i].log_speed = LOG_SPEED * bots[ i].p_log / bots[ i].speed_mul;
#line 387 "sketch.pde"
}
#line 388 "sketch.pde"
} 
#line 390 "sketch.pde"
void draw(void){ 
#line 391 "sketch.pde"
noStroke();
#line 392 "sketch.pde"
fill( 255, BG_FADE);
#line 393 "sketch.pde"
rect( 0, 0, width, height);
#line 394 "sketch.pde"
noFill();
#line 396 "sketch.pde"
float t = (float)( pmod( frame_no, TOTAL_FRAMES)) / (float)( TOTAL_FRAMES);
#line 399 "sketch.pde"
grid_raw_mhz = read_grid_drift_mhz( GRID_FILE);
#line 400 "sketch.pde"
if( frame_no == 0){ 
#line 401 "sketch.pde"
grid_drift_mhz = grid_raw_mhz;
#line 402 "sketch.pde"
grid_base_mhz = grid_raw_mhz;
#line 403 "sketch.pde"
} 
#line 404 "sketch.pde"
grid_drift_mhz += ( grid_raw_mhz - grid_drift_mhz) / 8.0;
#line 405 "sketch.pde"
grid_base_mhz += ( grid_raw_mhz - grid_base_mhz) / 240.0;
#line 406 "sketch.pde"
grid_g = constrain( grid_drift_mhz / 50.0, - 1.0, 1.0);
#line 407 "sketch.pde"
grid_dev = constrain( abs( grid_drift_mhz) / 50.0, 0.0, 1.5);
#line 408 "sketch.pde"
grid_delta = constrain( abs( grid_raw_mhz - grid_drift_mhz) / 10.0, 0.0, 2.0);
#line 409 "sketch.pde"
float flux_mhz = abs( grid_drift_mhz - grid_base_mhz);
#line 410 "sketch.pde"
grid_flux_norm = constrain( flux_mhz / 12.0 + abs( grid_drift_mhz) / 60.0, 0.0, 1.0);
#line 411 "sketch.pde"
float target_nb = STEER_MIN * pow( STEER_MAX / STEER_MIN, grid_flux_norm);
#line 412 "sketch.pde"
nb_radius += ( target_nb - nb_radius) / 10.0;
#line 413 "sketch.pde"
float sep_r = constrain( nb_radius * 0.08, 3.0, 18.0);
#line 414 "sketch.pde"
float steer_gain = 0.7 + 1.8 * grid_flux_norm;
#line 415 "sketch.pde"
grid_speed_mul = 0.45 + 1.45 * log( 1.0 + grid_dev * 3.0) + 0.35 * log( 1.0 + grid_delta * 2.0);
#line 416 "sketch.pde"
orbit_phase += ( 2.0f * PI / (float)( TOTAL_FRAMES)) * grid_speed_mul;
#line 417 "sketch.pde"
if( pmod( frame_no, 6) == 0) read_lagrange( LAGRANGE_FILE);
#line 418 "sketch.pde"
if( pmod( frame_no, 48) == 0) read_wind( WIND_FILE);
#line 421 "sketch.pde"
float *cx= (float *)_pde_array_new(N_PLANETS, sizeof(float));
#line 422 "sketch.pde"
float *cy= (float *)_pde_array_new(N_PLANETS, sizeof(float));
#line 423 "sketch.pde"
float *cw= (float *)_pde_array_new(N_PLANETS, sizeof(float));
#line 424 "sketch.pde"
for( int i = 0;
i < BOTS;
i ++ ){ 
#line 425 "sketch.pde"
cx[ bots[ i].p1] += bots[ i].x * bots[ i].pw1;
cy[ bots[ i].p1] += bots[ i].y * bots[ i].pw1;
cw[ bots[ i].p1] += bots[ i].pw1;
#line 426 "sketch.pde"
if( bots[ i].n_patrons >= 2){ 
#line 427 "sketch.pde"
cx[ bots[ i].p2] += bots[ i].x * bots[ i].pw2;
cy[ bots[ i].p2] += bots[ i].y * bots[ i].pw2;
cw[ bots[ i].p2] += bots[ i].pw2;
#line 428 "sketch.pde"
} 
#line 429 "sketch.pde"
if( bots[ i].n_patrons >= 3){ 
#line 430 "sketch.pde"
cx[ bots[ i].p3] += bots[ i].x * bots[ i].pw3;
cy[ bots[ i].p3] += bots[ i].y * bots[ i].pw3;
cw[ bots[ i].p3] += bots[ i].pw3;
#line 431 "sketch.pde"
}
#line 432 "sketch.pde"
} 
#line 433 "sketch.pde"
for( int p = 0;
p < N_PLANETS;
p ++ ){ 
#line 434 "sketch.pde"
if( cw[ p] > 0.0001){ cx[ p] /= cw[ p];
cy[ p] /= cw[ p];
} 
#line 435 "sketch.pde"
else{ cx[ p] = width * 0.5;
cy[ p] = height * 0.5;
}
#line 436 "sketch.pde"
} 
#line 439 "sketch.pde"
float bary_x = width * 0.5 + constrain( lag_x * 2.0, - width * 0.18, width * 0.18);
#line 440 "sketch.pde"
float bary_y = height * 0.5 + constrain( lag_y * 2.0, - height * 0.18, height * 0.18);
#line 441 "sketch.pde"
float r_scale = constrain( lag_r / 48.0, 0.55, 1.35);
#line 442 "sketch.pde"
float lag_pull = constrain( 0.6 + lag_speed * 0.8, 0.5, 2.2);
#line 443 "sketch.pde"
float *gx= (float *)_pde_array_new(N_PLANETS, sizeof(float));
#line 444 "sketch.pde"
float *gy= (float *)_pde_array_new(N_PLANETS, sizeof(float));
#line 445 "sketch.pde"
for( int p = 0;
p < N_PLANETS;
p ++ ){ 
#line 446 "sketch.pde"
float ka = planet_ang[ p] + orbit_phase + lag_orbit_rad * 0.25;
#line 447 "sketch.pde"
float rad_mod = ( 0.24 + 0.08 * constrain( planet_amp[ p] / 5.0, - 1.0, 1.0)) * r_scale;
#line 448 "sketch.pde"
gx[ p] = constrain( bary_x + rad_mod * width * cos( ka), MARGIN * 2.0, width - MARGIN * 2.0);
#line 449 "sketch.pde"
gy[ p] = constrain( bary_y + rad_mod * height * sin( ka), MARGIN * 2.0, height - MARGIN * 2.0);
#line 450 "sketch.pde"
} 
#line 452 "sketch.pde"
for( int i = 0;
i < BOTS;
i ++ ){ 
#line 455 "sketch.pde"
bots[ i].ax = 0;
bots[ i].ay = 0;
#line 457 "sketch.pde"
float sep_x = 0, sep_y = 0;
#line 458 "sketch.pde"
float ali_x = 0, ali_y = 0;
#line 459 "sketch.pde"
float coh_x = 0, coh_y = 0;
#line 460 "sketch.pde"
float n_w = 0.0;
#line 463 "sketch.pde"
for( int j = 0;
j < BOTS;
j ++ ){ 
#line 464 "sketch.pde"
if( j == i) continue;
#line 465 "sketch.pde"
float dx = bots[ j].x - bots[ i].x;
#line 466 "sketch.pde"
float dy = bots[ j].y - bots[ i].y;
#line 467 "sketch.pde"
float d2 = dx * dx + dy * dy;
#line 468 "sketch.pde"
if( d2 > 0.0001 && d2 < nb_radius * nb_radius){ 
#line 469 "sketch.pde"
float aff = shares_patron( i, j)? 1.8: 0.45;
#line 470 "sketch.pde"
n_w += aff;
#line 471 "sketch.pde"
ali_x += bots[ j].vx * aff;
ali_y += bots[ j].vy * aff;
#line 472 "sketch.pde"
coh_x += bots[ j].x * aff;
coh_y += bots[ j].y * aff;
#line 473 "sketch.pde"
if( d2 < sep_r * sep_r){ 
#line 474 "sketch.pde"
sep_x -= dx / d2;
sep_y -= dy / d2;
#line 475 "sketch.pde"
}
#line 476 "sketch.pde"
}
#line 477 "sketch.pde"
} 
#line 479 "sketch.pde"
if( n_w > 0.0001){ 
#line 480 "sketch.pde"
Bot_steer ( & bots[ i] , sep_x, sep_y, W_SEP * bots[ i].p_sep);
#line 481 "sketch.pde"
Bot_steer ( & bots[ i] , ali_x / n_w - bots[ i].vx, ali_y / n_w - bots[ i].vy, W_ALI * steer_gain * bots[ i].p_ali);
#line 482 "sketch.pde"
Bot_steer ( & bots[ i] , coh_x / n_w - bots[ i].x, coh_y / n_w - bots[ i].y, W_COH * steer_gain * bots[ i].p_coh);
#line 483 "sketch.pde"
} 
#line 486 "sketch.pde"
float goal_x = bots[ i].pw1 * gx[ bots[ i].p1] + bots[ i].pw2 * gx[ bots[ i].p2] + bots[ i].pw3 * gx[ bots[ i].p3];
#line 487 "sketch.pde"
float goal_y = bots[ i].pw1 * gy[ bots[ i].p1] + bots[ i].pw2 * gy[ bots[ i].p2] + bots[ i].pw3 * gy[ bots[ i].p3];
#line 488 "sketch.pde"
float mid_x = bots[ i].pw1 * cx[ bots[ i].p1] + bots[ i].pw2 * cx[ bots[ i].p2] + bots[ i].pw3 * cx[ bots[ i].p3];
#line 489 "sketch.pde"
float mid_y = bots[ i].pw1 * cy[ bots[ i].p1] + bots[ i].pw2 * cy[ bots[ i].p2] + bots[ i].pw3 * cy[ bots[ i].p3];
#line 490 "sketch.pde"
float p_flux = bots[ i].pw1 * planet_amp[ bots[ i].p1] + bots[ i].pw2 * planet_amp[ bots[ i].p2] + bots[ i].pw3 * planet_amp[ bots[ i].p3];
#line 492 "sketch.pde"
float gx_dx = goal_x - bots[ i].x;
#line 493 "sketch.pde"
float gx_dy = goal_y - bots[ i].y;
#line 494 "sketch.pde"
Bot_steer ( & bots[ i] , gx_dx, gx_dy, W_SEEK * steer_gain);
#line 495 "sketch.pde"
Bot_steer ( & bots[ i] , mid_x - bots[ i].x, mid_y - bots[ i].y, W_MID * lag_pull);
#line 497 "sketch.pde"
Bot_steer ( & bots[ i] , - gx_dy, gx_dx, bots[ i].p_swirl * ( 0.5 + 0.25 * constrain( p_flux / 4.0, - 1.0, 1.0)));
#line 499 "sketch.pde"
Bot_steer ( & bots[ i] , grid_g * cos( orbit_phase + (float)( i) * 0.3), grid_g * sin( orbit_phase + (float)( i) * 0.3), W_GRID + GACC);
#line 502 "sketch.pde"
float wproj = ( bots[ i].x * wind_vx + bots[ i].y * wind_vy) * 0.012;
#line 503 "sketch.pde"
float gust = 1.0 + wind_gust_amp * ( 0.55 * sin( orbit_phase * 14.0 - wproj) + 0.45 * sin( (float)( frame_no) * 0.045 + (float)( i) * 0.17));
#line 504 "sketch.pde"
float sail = ( 0.65 + 0.55 * bots[ i].p_spd) / max( 0.5, bots[ i].p_log);
#line 505 "sketch.pde"
float w_mag = W_WIND * wind_strength * max( 0.15, gust) * sail;
#line 506 "sketch.pde"
float wturb = 0.22 * wind_gust_amp * cos( orbit_phase * 9.0 + wproj * 1.3 + (float)( i) * 0.11);
#line 507 "sketch.pde"
Bot_steer ( & bots[ i] , wind_vx - wind_vy * wturb, wind_vy + wind_vx * wturb, w_mag);
#line 510 "sketch.pde"
if( bots[ i].x < MARGIN) bots[ i].ax += ( MARGIN - bots[ i].x) * 0.035;
#line 511 "sketch.pde"
if( bots[ i].x > width - MARGIN) bots[ i].ax -= ( bots[ i].x - ( width - MARGIN)) * 0.035;
#line 512 "sketch.pde"
if( bots[ i].y < MARGIN) bots[ i].ay += ( MARGIN - bots[ i].y) * 0.035;
#line 513 "sketch.pde"
if( bots[ i].y > height - MARGIN) bots[ i].ay -= ( bots[ i].y - ( height - MARGIN)) * 0.035;
#line 515 "sketch.pde"
Bot_clampForce ( & bots[ i]);
#line 516 "sketch.pde"
Bot_update ( & bots[ i]);
#line 519 "sketch.pde"
float lx = bots[ i].x - bots[ i].px, ly = bots[ i].y - bots[ i].py;
#line 520 "sketch.pde"
float ll = sqrt( lx * lx + ly * ly) + 0.0001;
#line 521 "sketch.pde"
float dyn = log( 1.0 + ll * 2.0);
#line 522 "sketch.pde"
int ink = ( int) constrain( 24.0 * dyn * ( 1.0 + GACC * grid_g), 8, 255);
#line 523 "sketch.pde"
float perp_x = - ly / ll * grid_g * GPOS;
#line 524 "sketch.pde"
float perp_y = lx / ll * grid_g * GPOS;
#line 525 "sketch.pde"
stroke( 0, 0, 0, ink);
#line 526 "sketch.pde"
strokeWeight( 0.35 + 0.35 * dyn * ( 1.0 + 0.5 * grid_g));
#line 527 "sketch.pde"
line( bots[ i].px, bots[ i].py, bots[ i].x + perp_x, bots[ i].y + perp_y);
#line 528 "sketch.pde"
} 
#line 532 "sketch.pde"
if( RENDER){ 
#line 533 "sketch.pde"
saveFrame( _pde_cat( _pde_numf( FRAMES_DIR), "/frame_####.png"));
#line 534 "sketch.pde"
} 
#line 535 "sketch.pde"
if( save_one){ 
#line 536 "sketch.pde"
saveFrame( "snap_####.png");
#line 537 "sketch.pde"
save_one = false;
#line 538 "sketch.pde"
} 
#line 539 "sketch.pde"
frame_no ++ ;
#line 540 "sketch.pde"
if( RENDER && frame_no >= TOTAL_FRAMES) exit_sketch();
#line 541 "sketch.pde"
} 
#line 543 "sketch.pde"
void keyPressed_event(void){ 
#line 544 "sketch.pde"
if( key == ' '){ 
#line 545 "sketch.pde"
save_one = true;
#line 546 "sketch.pde"
}
#line 547 "sketch.pde"
}
Bot Bot_ctor(float X, float Y, float VX, float VY) {
  Bot __self = {0};
  Bot *self = &__self;
self->x = X;
self->y = Y;
self->vx = VX;
self->vy = VY;
self->px = X;
self->py = Y;
self->ax = 0;
self->ay = 0;
self->tx = X;
self->ty = Y;
self->log_speed = LOG_SPEED;
self->speed_mul = 1.0;
self->maxspeed = SPEED_MAX;
self->minspeed = SPEED_MIN;
self->n_patrons = 1;
self->p1 = 0;
self->p2 = 1;
self->p3 = 2;
self->pw1 = 1.0;
self->pw2 = 0.0;
self->pw3 = 0.0;
self->p_coh = 1.0;
self->p_ali = 1.0;
self->p_sep = 1.0;
self->p_spd = 1.0;
self->p_log = 1.0;
self->p_swirl = 0.0;
  return __self;
}


void Bot_steer(Bot *self, float dx, float dy, float weight) {
float len = sqrt( dx * dx + dy * dy);
if( len < 0.00001) return;
float cur_max = self->maxspeed * grid_speed_mul;
float sx = dx / len * cur_max - self->vx;
float sy = dy / len * cur_max - self->vy;
float sl = sqrt( sx * sx + sy * sy);
if( sl > 0.00001){ float mag = FORCE_MAX * log( 1.0 + sl / FORCE_MAX);
sx = sx / sl * mag;
sy = sy / sl * mag;
} self->ax += weight * sx;
self->ay += weight * sy;
}


void Bot_clampForce(Bot *self) {
float l = sqrt( self->ax * self->ax + self->ay * self->ay);
if( l > 0.00001){ float cap = FORCE_MAX * 1.5;
float ml = cap * log( 1.0 + l / cap) / log( 2.0);
self->ax = self->ax / l * ml;
self->ay = self->ay / l * ml;
}}


void Bot_update(Bot *self) {
self->vx += self->ax;
self->vy += self->ay;
float cur_max = self->maxspeed * grid_speed_mul;
float cur_min = self->minspeed * grid_speed_mul;
float s = sqrt( self->vx * self->vx + self->vy * self->vy);
if( s > 0.00001){ float log_s = cur_max * log( 1.0 + s / cur_max) / log( 2.0);
if( log_s < cur_min) log_s = cur_min;
self->vx = self->vx / s * log_s;
self->vy = self->vy / s * log_s;
} self->tx += self->vx;
self->ty += self->vy;
self->tx += ( self->x - self->tx) * 0.04;
self->ty += ( self->y - self->ty) * 0.04;
if( self->tx < MARGIN){ self->tx = MARGIN;
self->vx = abs( self->vx);
} if( self->tx > width - MARGIN){ self->tx = width - MARGIN;
self->vx = - abs( self->vx);
} if( self->ty < MARGIN){ self->ty = MARGIN;
self->vy = abs( self->vy);
} if( self->ty > height - MARGIN){ self->ty = height - MARGIN;
self->vy = - abs( self->vy);
} float eff_log = max( 2.0, self->log_speed / sqrt( grid_speed_mul));
self->px = self->x;
self->py = self->y;
self->x += ( self->tx - self->x) / eff_log;
self->y += ( self->ty - self->y) / eff_log;
if( self->x < 1.0) self->x = 1.0;
if( self->x > width - 1.0) self->x = width - 1.0;
if( self->y < 1.0) self->y = 1.0;
if( self->y > height - 1.0) self->y = height - 1.0;
}


static void _pde_global_init(void) {
    planet_ang = (float *)_pde_array_new(6, sizeof(float));
    planet_amp = (float *)_pde_array_new(6, sizeof(float));
    planet_amp = (float *)_pde_array_new(6, sizeof(float));
}


int main(void) {
    _pde_global_init();
    setup();
    if (_windowInit == 0) size3(640, 480, "Processing Ray");
    while (!WindowShouldClose() && !_exitRequested) {
        beginDraw();
        if (_loopRunning || _redrawPending) {
            _redrawPending = false;
            draw();
        }
        endDraw();
    }
    destroyProcessing();
    CloseWindow();
    return 0;
}
