/*
 * flock_live2.pde — mod of flock_live (REÁLNÁ Processing skica)
 * workflow: pp -> pp2c flock_live2.pde > flock_live2.c && gcc ...
 *
 * boids: separace + zarovnání + soudržnost
 *      + seek pohyblivého cíle (Lissajous–Borges, perioda = smyčka)
 *      + bílá deska (těžiště hejna)
 *      + meze síly/rychlosti, měkké odrazování od okrajů
 *      + logaritmický (asymptotický) pohyb x += (tx - x) / log_speed
 *        (ze starých 2007 skic: AnotherBoids/Castice, dinamicMotion_12d, MassFullInteract)
 * každý bot kreslí černou tuší na bílé pozadí; plátno 932x576 (zlatý řez φ, P2D) + živý vítr z boxC
 * N=3600 snímků @24 fps; ffmpeg palindrom -> bezešvá smyčka
 */

int BOTS         = 512;
int CLUSTERS     = 4;   // vic clusteru: K sub-hejen, vlastni cil + tz + bez globalniho slucovani
int TOTAL_FRAMES = 3600;
int FPS          = 24;

float NB_RADIUS  = 46.0;
float SEP_RADIUS = 4.0;    // stažená repulse na 4 px
float W_SEP  = 11.0;   // repulze vyvazena pro silnejsi pritazlivost
float W_ALI  = 0.9;
float W_COH  = 2.4;    // silnejsi vzajemna pritazlivost castic
float W_SEEK = 0.95;   // silnejsi tah k cilum clusteru
float W_MID  = 0.45;   // silnejsi tah k tezisti clusteru
float FORCE_MAX = 0.10;
float SPEED_MAX = 2.1;   // klidnejsi plynula kresba (P2D)
float SPEED_MIN = 0.55;
float MARGIN    = 18.0;
float LOG_SPEED = 16.0;   // logaritmicky dojezd (2007 AnotherBoids / dinamicMotion_12d: x += (tx - x) / log_speed)
boolean RENDER = false;   // pri ladeni nerenderovat snímky; zapnout az po odladeni



String FRAMES_DIR = "/tmp/opencode/flock_live2_frames";
String GRID_FILE = "/dev/shm/grid50.json";   // observator: 50 Hz odchylky (Continental Grid Live)
float W_GRID = 0.4;   // silnejsi vliv gridu (acc)
float GACC = 0.4;     // odchylka -> acc
float GVEL = 0.3;     // odchylka -> vel
float GPOS = 1.5;     // odchylka -> pos/kresba                          // slaby vliv gridu na kresbu/steering
float grid_drift_mhz = 0.0;                   // 50Hz odchylka v mHz (vyhlazena)
float grid_g = 0.0;                           // normalizovana odchylka [-1,1]
float grid_raw_mhz = 0.0;                     // okamzita 50Hz odchylka v mHz
float grid_dev = 0.0;                         // |odchylka| / 50 mHz
float grid_delta = 0.0;                       // okamzity skok odchylky (puls)
float grid_speed_mul = 1.0;                   // vysledny nasobic rychlosti z 50Hz odchylky
float orbit_phase = 0.0;                      // faze rotace 4 clusteru (dycha s 50Hz rychlosti)
boolean save_one = false;                     // mezernik ulozi jeden snimek
int BG_FADE = 6;                              // jemne mizeni pozadi (CRT fosfor)
float STEER_MIN = 5.0;                        // minimalni dosah steeringu pri klidnem 50Hz gridu (px)
float STEER_MAX = 500.0;                      // maximalni dosah steeringu pri silnem 50Hz fluxu (px)
float nb_radius = 46.0;                       // dynamicky polomer sousedstvi (5..500 px)
float grid_base_mhz = 0.0;                    // pomaly zaklad 50Hz pro detekci ziveho fluxu
float grid_flux_norm = 0.0;                   // normalizovany flux [0..1]
String LAGRANGE_FILE = "/dev/shm/drkota_clock_status.json"; // ziva Lagrange telemetrie (lagrange_stream.py)
int N_PLANETS = 6;                            // 0=Jupiter, 1=Saturn, 2=Earth, 3=Venus, 4=Mars, 5=Mercury
float lag_x = 0.0;                            // pozice Lagrange jehly X (mm)
float lag_y = 0.0;                            // pozice Lagrange jehly Y (mm)
float lag_r = 45.0;                           // polomer Lagrange orbity (mm)
float lag_orbit_rad = 0.0;                    // faze orbity v radianech
float lag_speed = 1.0;                        // speed_multiplier z Lagrange hodin
float[] planet_ang = new float[6];            // aktualni L4 uhly planet (rad)
float[] planet_amp = new float[6];            // Fourierovy amplitudy planet (val_mm)
String WIND_FILE = "/mnt/data/drkota_weather.json"; // zivy vitr z boxC (Open-Meteo / stanice)
float W_WIND = 1.15;                                // sila vanuti vetru na boidy
float wind_kmh = 5.4;                               // rychlost vetru (km/h)
float wind_gusts_kmh = 10.0;                        // narazy vetru (km/h)
float wind_dir_deg = 180.0;                         // smer ODKUD vitr fouka (deg, 0=S, 90=V, 180=J, 270=Z)
float wind_vx = 0.0;                                // vyhlazeny vektor vanuti X (kam fouka)
float wind_vy = -1.0;                               // vyhlazeny vektor vanuti Y (kam fouka)
float wind_strength = 0.4;                          // normalizovana sila vetru
float wind_gust_amp = 0.3;                          // amplituda poryvu

// precist 50Hz odchylku z grid50.json (drift_mhz) pres loadJSONObject s try/catch (odolne vuci mid-write)
float read_grid_drift_mhz(String file) {
  try {
    JSONObject g = loadJSONObject(file);
    if (g == null) return grid_raw_mhz;
    return g.getFloat("drift_mhz", grid_raw_mhz);
  } catch (Exception e) {
    return grid_raw_mhz;
  }
}

// precist zivou Lagrange telemetrii (L4 uhly planet, Fourierovy amplitudy, barycentrum a rychlost)
void read_lagrange(String file) {
  JSONObject j = null;
  try {
    j = loadJSONObject(file);
  } catch (Exception e) {
    return;
  }
  if (j == null) return;

  float pct = j.getFloat("orbit_progress_pct", 0.0);
  lag_orbit_rad = pct * 0.01 * 2.0f * PI;
  float sp = j.getFloat("speed_multiplier", 1.0);
  if (sp > 0.05) lag_speed += (sp - lag_speed) / 8.0;

  JSONObject pos = j.getJSONObject("pos_mm");
  if (pos != null) {
    float rx = pos.getFloat("x", lag_x);
    float ry = pos.getFloat("y", lag_y);
    float rr = pos.getFloat("r", lag_r);
    lag_x += (rx - lag_x) / 10.0;
    lag_y += (ry - lag_y) / 10.0;
    lag_r += (rr - lag_r) / 10.0;
  }

  JSONObject pl = j.getJSONObject("planets");
  if (pl != null) {
    JSONObject p0 = pl.getJSONObject("Jupiter");
    if (p0 != null) planet_ang[0] = radians(p0.getFloat("l4_deg", 0.0));
    JSONObject p1 = pl.getJSONObject("Saturn");
    if (p1 != null) planet_ang[1] = radians(p1.getFloat("l4_deg", 60.0));
    JSONObject p2 = pl.getJSONObject("Earth");
    if (p2 != null) planet_ang[2] = radians(p2.getFloat("l4_deg", 120.0));
    JSONObject p3 = pl.getJSONObject("Venus");
    if (p3 != null) planet_ang[3] = radians(p3.getFloat("l4_deg", 180.0));
    JSONObject p4 = pl.getJSONObject("Mars");
    if (p4 != null) planet_ang[4] = radians(p4.getFloat("l4_deg", 240.0));
    JSONObject p5 = pl.getJSONObject("Mercury");
    if (p5 != null) planet_ang[5] = radians(p5.getFloat("l4_deg", 300.0));
  }

  JSONObject fs = j.getJSONObject("fourier_synthesis");
  if (fs != null) {
    JSONObject f0 = fs.getJSONObject("Jupiter");
    if (f0 != null) planet_amp[0] = f0.getFloat("val_mm", 0.0);
    JSONObject f1 = fs.getJSONObject("Saturn");
    if (f1 != null) planet_amp[1] = f1.getFloat("val_mm", 0.0);
    JSONObject f2 = fs.getJSONObject("Earth");
    if (f2 != null) planet_amp[2] = f2.getFloat("val_mm", 0.0);
    JSONObject f3 = fs.getJSONObject("Venus");
    if (f3 != null) planet_amp[3] = f3.getFloat("val_mm", 0.0);
    JSONObject f4 = fs.getJSONObject("Mars");
    if (f4 != null) planet_amp[4] = f4.getFloat("val_mm", 0.0);
    JSONObject f5 = fs.getJSONObject("Mercury");
    if (f5 != null) planet_amp[5] = f5.getFloat("val_mm", 0.0);
  }
}

// precist zivy vitr z boxC (/mnt/data/drkota_weather.json), fallback z Lagrange clock statusu
void read_wind(String file) {
  JSONObject w = null;
  try {
    w = loadJSONObject(file);
  } catch (Exception e) {
    w = null;
  }
  if (w == null) {
    try {
      JSONObject lj = loadJSONObject(LAGRANGE_FILE);
      if (lj != null) w = lj.getJSONObject("weather");
    } catch (Exception e) {
      return;
    }
  }
  if (w == null) return;

  float rk = w.getFloat("wind_kmh", wind_kmh);
  float rd = w.getFloat("wind_dir_deg", wind_dir_deg);
  float rg = w.getFloat("wind_gusts_kmh", rk * 1.4);
  wind_kmh += (rk - wind_kmh) / 6.0;
  wind_gusts_kmh += (rg - wind_gusts_kmh) / 6.0;
  wind_dir_deg = rd;

  float to_rad = radians(rd + 180.0);
  float twx = sin(to_rad);
  float twy = -cos(to_rad);
  wind_vx += (twx - wind_vx) / 8.0;
  wind_vy += (twy - wind_vy) / 8.0;
  float wl = sqrt(wind_vx*wind_vx + wind_vy*wind_vy);
  if (wl > 0.0001) { wind_vx /= wl; wind_vy /= wl; }
  float t_str = constrain(0.20 + 0.90 * log(1.0 + max(0.0, wind_kmh) / 6.0), 0.12, 2.2);
  float t_gst = constrain(max(0.0, wind_gusts_kmh - wind_kmh) / 14.0, 0.08, 1.5);
  wind_strength += (t_str - wind_strength) / 8.0;
  wind_gust_amp += (t_gst - wind_gust_amp) / 8.0;
}

// planetarni povahy: 0=Jupiter, 1=Saturn, 2=Earth, 3=Venus, 4=Mars, 5=Mercury
float planet_coh(int p) {
  if (p == 0) return 1.60;
  if (p == 1) return 1.10;
  if (p == 2) return 1.20;
  if (p == 3) return 1.50;
  if (p == 4) return 0.75;
  return 0.85;
}
float planet_ali(int p) {
  if (p == 0) return 1.00;
  if (p == 1) return 1.70;
  if (p == 2) return 1.10;
  if (p == 3) return 1.20;
  if (p == 4) return 0.90;
  return 0.80;
}
float planet_sep(int p) {
  if (p == 0) return 0.70;
  if (p == 1) return 1.10;
  if (p == 2) return 1.00;
  if (p == 3) return 0.65;
  if (p == 4) return 1.65;
  return 1.25;
}
float planet_spd(int p) {
  if (p == 0) return 0.85;
  if (p == 1) return 0.95;
  if (p == 2) return 1.00;
  if (p == 3) return 1.05;
  if (p == 4) return 1.45;
  return 1.60;
}
float planet_log(int p) {
  if (p == 0) return 1.50;
  if (p == 1) return 1.30;
  if (p == 2) return 1.00;
  if (p == 3) return 1.20;
  if (p == 4) return 0.65;
  return 0.50;
}
float planet_swirl(int p) {
  if (p == 0) return 0.20;
  if (p == 1) return 0.55;
  if (p == 2) return 0.25;
  if (p == 3) return 0.75;
  if (p == 4) return -0.45;
  return -0.75;
}

Bot[] bots;
int frame_no = 0;

boolean shares_patron(int i, int j) {
  int a1 = bots[i].p1;
  int a2 = (bots[i].n_patrons >= 2) ? bots[i].p2 : -1;
  int a3 = (bots[i].n_patrons >= 3) ? bots[i].p3 : -1;
  int b1 = bots[j].p1;
  int b2 = (bots[j].n_patrons >= 2) ? bots[j].p2 : -2;
  int b3 = (bots[j].n_patrons >= 3) ? bots[j].p3 : -3;
  if (a1 == b1 || a1 == b2 || a1 == b3) return true;
  if (a2 >= 0 && (a2 == b1 || a2 == b2 || a2 == b3)) return true;
  if (a3 >= 0 && (a3 == b1 || a3 == b2 || a3 == b3)) return true;
  return false;
}

class Bot {
  float x, y;      // poloha
  float vx, vy;    // rychlost
  float px, py;    // minulá poloha pera (minulé pos)
  float ax, ay;    // akumulovaná síla = ACC tento snímek
  float tx, ty;    // cílová poloha pro logaritmický dojezd
  float log_speed; // per-bot dělitel logaritmického pohybu
  float speed_mul; // RUZNE RYCHLOSTI boidu
  float maxspeed;  // per-bot mez rychlosti
  float minspeed;  // per-bot minimum rychlosti
  int n_patrons;   // 1, 2 nebo 3 planetarni patroni
  int p1, p2, p3;  // indexy planet 0..5
  float pw1, pw2, pw3; // normalizovane vahy patronu (soucet = 1.0)
  float p_coh, p_ali, p_sep, p_spd, p_log, p_swirl; // slozeny charakter z patronu

  Bot(float X, float Y, float VX, float VY) {
    x = X; y = Y; vx = VX; vy = VY; px = X; py = Y; ax = 0; ay = 0; tx = X; ty = Y; log_speed = LOG_SPEED; speed_mul=1.0; maxspeed=SPEED_MAX; minspeed=SPEED_MIN;
    n_patrons = 1; p1 = 0; p2 = 1; p3 = 2; pw1 = 1.0; pw2 = 0.0; pw3 = 0.0;
    p_coh = 1.0; p_ali = 1.0; p_sep = 1.0; p_spd = 1.0; p_log = 1.0; p_swirl = 0.0;
  }

  // Reynolds steering: desired (->cur_max) - velocity, logaritmicky komprimovano, přičíst s váhou
  void steer(float dx, float dy, float weight) {
    float len = sqrt(dx*dx + dy*dy);
    if (len < 0.00001) return;
    float cur_max = maxspeed * grid_speed_mul;
    float sx = dx/len*cur_max - vx;
    float sy = dy/len*cur_max - vy;
    float sl = sqrt(sx*sx + sy*sy);
    if (sl > 0.00001) {
      float mag = FORCE_MAX * log(1.0 + sl / FORCE_MAX);
      sx = sx / sl * mag;
      sy = sy / sl * mag;
    }
    ax += weight*sx;
    ay += weight*sy;
  }

  void clampForce() {
    float l = sqrt(ax*ax + ay*ay);
    if (l > 0.00001) {
      float cap = FORCE_MAX * 1.5;
      float ml = cap * log(1.0 + l / cap) / log(2.0);
      ax = ax / l * ml;
      ay = ay / l * ml;
    }
  }

  void update() {
    // acc -> vel (logaritmická komprese rychlosti); 50Hz odchylka řídí rychlost bez směrového tahu do (0,0)
    vx += ax;
    vy += ay;
    float cur_max = maxspeed * grid_speed_mul;
    float cur_min = minspeed * grid_speed_mul;
    float s = sqrt(vx*vx + vy*vy);
    if (s > 0.00001) {
      float log_s = cur_max * log(1.0 + s / cur_max) / log(2.0);
      if (log_s < cur_min) log_s = cur_min;
      vx = vx / s * log_s;
      vy = vy / s * log_s;
    }

    // cista integrace cile bez DC tahu do (0,0)
    tx += vx;
    ty += vy;
    tx += (x - tx) * 0.04;
    ty += (y - ty) * 0.04;

    // symetricky odraz cile uvnitr platna
    if (tx < MARGIN)          { tx = MARGIN;          vx =  abs(vx); }
    if (tx > width - MARGIN)  { tx = width - MARGIN;  vx = -abs(vx); }
    if (ty < MARGIN)          { ty = MARGIN;          vy =  abs(vy); }
    if (ty > height - MARGIN) { ty = height - MARGIN; vy = -abs(vy); }

    // logaritmicky (asymptoticky) dojezd ze starych skic, sviznejsi pri vetsi 50Hz odchylce
    float eff_log = max(2.0, log_speed / sqrt(grid_speed_mul));
    px = x;
    py = y;
    x += (tx - x) / eff_log;
    y += (ty - y) / eff_log;

    // pojistka polohy uvnitr platna
    if (x < 1.0)          x = 1.0;
    if (x > width - 1.0)  x = width - 1.0;
    if (y < 1.0)          y = 1.0;
    if (y > height - 1.0) y = height - 1.0;
  }
}

void setup() {
  size(932, 576, P2D);
  frameRate(FPS);
  randomSeed(36);   // preserve original dynamics: NO _noiseReshuffle consuming rand()
  background(255);
  noFill();
  strokeWeight(0.5);

  for (int c = 0; c < N_PLANETS; c++) {
    planet_ang[c] = 2.0f * PI * c / N_PLANETS;
    planet_amp[c] = 1.0;
  }
  read_lagrange(LAGRANGE_FILE);
  read_wind(WIND_FILE);

  bots = new Bot[BOTS];
  for (int i = 0; i < BOTS; i++) {
    float X = random(MARGIN, width - MARGIN);
    float Y = random(MARGIN, height - MARGIN);
    float a = random(0.0, 2.0f*PI);
    float s = random(SPEED_MIN, SPEED_MAX);
    bots[i] = new Bot(X, Y, cos(a)*s, sin(a)*s);
    bots[i].speed_mul = random(0.5, 1.5);               // RUZNE RYCHLOSTI boidu

    float rpat = random(1.0);
    int np = 2;
    if (rpat < 0.25) np = 1;
    else if (rpat > 0.70) np = 3;
    int q1 = i % N_PLANETS;
    int q2 = (q1 + 1 + (int)random(5)) % N_PLANETS;
    int q3 = (q2 + 1 + (int)random(4)) % N_PLANETS;
    float w1 = random(0.35, 1.0);
    float w2 = (np >= 2) ? random(0.25, 0.9) : 0.0;
    float w3 = (np >= 3) ? random(0.15, 0.7) : 0.0;
    float ws = w1 + w2 + w3;
    w1 /= ws; w2 /= ws; w3 /= ws;

    bots[i].n_patrons = np;
    bots[i].p1 = q1; bots[i].p2 = q2; bots[i].p3 = q3;
    bots[i].pw1 = w1; bots[i].pw2 = w2; bots[i].pw3 = w3;
    bots[i].p_coh   = w1*planet_coh(q1)   + w2*planet_coh(q2)   + w3*planet_coh(q3);
    bots[i].p_ali   = w1*planet_ali(q1)   + w2*planet_ali(q2)   + w3*planet_ali(q3);
    bots[i].p_sep   = w1*planet_sep(q1)   + w2*planet_sep(q2)   + w3*planet_sep(q3);
    bots[i].p_spd   = w1*planet_spd(q1)   + w2*planet_spd(q2)   + w3*planet_spd(q3);
    bots[i].p_log   = w1*planet_log(q1)   + w2*planet_log(q2)   + w3*planet_log(q3);
    bots[i].p_swirl = w1*planet_swirl(q1) + w2*planet_swirl(q2) + w3*planet_swirl(q3);

    bots[i].maxspeed = SPEED_MAX * bots[i].speed_mul * bots[i].p_spd;
    bots[i].minspeed = SPEED_MIN * bots[i].speed_mul * bots[i].p_spd;
    bots[i].log_speed = LOG_SPEED * bots[i].p_log / bots[i].speed_mul;
  }
}

void draw() {
  noStroke();
  fill(255, BG_FADE);
  rect(0, 0, width, height);
  noFill();

  float t = float(frame_no % TOTAL_FRAMES) / float(TOTAL_FRAMES);

  // 50 Hz odchylky a zivy frekvencni flux (dramaticky meni steering 5..500 px i rychlost)
  grid_raw_mhz = read_grid_drift_mhz(GRID_FILE);
  if (frame_no == 0) {
    grid_drift_mhz = grid_raw_mhz;
    grid_base_mhz = grid_raw_mhz;
  }
  grid_drift_mhz += (grid_raw_mhz - grid_drift_mhz) / 8.0;
  grid_base_mhz  += (grid_raw_mhz - grid_base_mhz)  / 240.0;
  grid_g = constrain(grid_drift_mhz / 50.0, -1.0, 1.0);
  grid_dev = constrain(abs(grid_drift_mhz) / 50.0, 0.0, 1.5);
  grid_delta = constrain(abs(grid_raw_mhz - grid_drift_mhz) / 10.0, 0.0, 2.0);
  float flux_mhz = abs(grid_drift_mhz - grid_base_mhz);
  grid_flux_norm = constrain(flux_mhz / 12.0 + abs(grid_drift_mhz) / 60.0, 0.0, 1.0);
  float target_nb = STEER_MIN * pow(STEER_MAX / STEER_MIN, grid_flux_norm);
  nb_radius += (target_nb - nb_radius) / 10.0;
  float sep_r = constrain(nb_radius * 0.08, 3.0, 18.0);
  float steer_gain = 0.7 + 1.8 * grid_flux_norm;
  grid_speed_mul = 0.45 + 1.45 * log(1.0 + grid_dev * 3.0) + 0.35 * log(1.0 + grid_delta * 2.0);
  orbit_phase += (2.0f * PI / float(TOTAL_FRAMES)) * grid_speed_mul;
  if (frame_no % 6 == 0) read_lagrange(LAGRANGE_FILE);
  if (frame_no % 48 == 0) read_wind(WIND_FILE);

  // 6 planetarnich clusteru rizenych zivymi Lagrange daty (vazene teziste podle patronu)
  float[] cx = new float[N_PLANETS];
  float[] cy = new float[N_PLANETS];
  float[] cw = new float[N_PLANETS];
  for (int i = 0; i < BOTS; i++) {
    cx[bots[i].p1] += bots[i].x * bots[i].pw1; cy[bots[i].p1] += bots[i].y * bots[i].pw1; cw[bots[i].p1] += bots[i].pw1;
    if (bots[i].n_patrons >= 2) {
      cx[bots[i].p2] += bots[i].x * bots[i].pw2; cy[bots[i].p2] += bots[i].y * bots[i].pw2; cw[bots[i].p2] += bots[i].pw2;
    }
    if (bots[i].n_patrons >= 3) {
      cx[bots[i].p3] += bots[i].x * bots[i].pw3; cy[bots[i].p3] += bots[i].y * bots[i].pw3; cw[bots[i].p3] += bots[i].pw3;
    }
  }
  for (int p = 0; p < N_PLANETS; p++) {
    if (cw[p] > 0.0001) { cx[p] /= cw[p]; cy[p] /= cw[p]; }
    else { cx[p] = width * 0.5; cy[p] = height * 0.5; }
  }

  // 6 zivych Lagrange L4 planetarnich atraktoru kolem barycentra jehly
  float bary_x = width * 0.5 + constrain(lag_x * 2.0, -width * 0.18, width * 0.18);
  float bary_y = height * 0.5 + constrain(lag_y * 2.0, -height * 0.18, height * 0.18);
  float r_scale = constrain(lag_r / 48.0, 0.55, 1.35);
  float lag_pull = constrain(0.6 + lag_speed * 0.8, 0.5, 2.2);
  float[] gx = new float[N_PLANETS];
  float[] gy = new float[N_PLANETS];
  for (int p = 0; p < N_PLANETS; p++) {
    float ka = planet_ang[p] + orbit_phase + lag_orbit_rad * 0.25;
    float rad_mod = (0.24 + 0.08 * constrain(planet_amp[p] / 5.0, -1.0, 1.0)) * r_scale;
    gx[p] = constrain(bary_x + rad_mod * width  * cos(ka), MARGIN * 2.0, width  - MARGIN * 2.0);
    gy[p] = constrain(bary_y + rad_mod * height * sin(ka), MARGIN * 2.0, height - MARGIN * 2.0);
  }

  for (int i = 0; i < BOTS; i++) {
    // pozor: pde2c preklada Bot na C struct KOPII. NE "Bot b = bots[i];"!
    // vse menit primo na bots[i] (in-place, sekvencne jako puvodni raw-C Bot *b=&bots[i]).
    bots[i].ax = 0; bots[i].ay = 0;

    float sep_x = 0, sep_y = 0;
    float ali_x = 0, ali_y = 0;
    float coh_x = 0, coh_y = 0;
    float n_w = 0.0;

    // sousedství: dynamický dosah 5..500 px podle 50Hz fluxu + planetarni afinita patronu
    for (int j = 0; j < BOTS; j++) {
      if (j == i) continue;
      float dx = bots[j].x - bots[i].x;
      float dy = bots[j].y - bots[i].y;
      float d2 = dx*dx + dy*dy;
      if (d2 > 0.0001 && d2 < nb_radius*nb_radius) {
        float aff = shares_patron(i, j) ? 1.8 : 0.45;
        n_w += aff;
        ali_x += bots[j].vx * aff; ali_y += bots[j].vy * aff;
        coh_x += bots[j].x  * aff; coh_y += bots[j].y  * aff;
        if (d2 < sep_r*sep_r) {   // odpuzování ~1/r^2, škálované s nb_radius
          sep_x -= dx/d2; sep_y -= dy/d2;
        }
      }
    }

    if (n_w > 0.0001) {
      bots[i].steer(sep_x, sep_y, W_SEP * bots[i].p_sep);                                       // separace podle patronu
      bots[i].steer(ali_x/n_w - bots[i].vx, ali_y/n_w - bots[i].vy, W_ALI * steer_gain * bots[i].p_ali); // zarovnání
      bots[i].steer(coh_x/n_w - bots[i].x,  coh_y/n_w - bots[i].y,  W_COH * steer_gain * bots[i].p_coh); // soudržnost
    }

    // slozeny Lagrange cil a teziste podle kombinace patronu (1..3 planety)
    float goal_x = bots[i].pw1*gx[bots[i].p1] + bots[i].pw2*gx[bots[i].p2] + bots[i].pw3*gx[bots[i].p3];
    float goal_y = bots[i].pw1*gy[bots[i].p1] + bots[i].pw2*gy[bots[i].p2] + bots[i].pw3*gy[bots[i].p3];
    float mid_x  = bots[i].pw1*cx[bots[i].p1] + bots[i].pw2*cx[bots[i].p2] + bots[i].pw3*cx[bots[i].p3];
    float mid_y  = bots[i].pw1*cy[bots[i].p1] + bots[i].pw2*cy[bots[i].p2] + bots[i].pw3*cy[bots[i].p3];
    float p_flux = bots[i].pw1*planet_amp[bots[i].p1] + bots[i].pw2*planet_amp[bots[i].p2] + bots[i].pw3*planet_amp[bots[i].p3];

    float gx_dx = goal_x - bots[i].x;
    float gx_dy = goal_y - bots[i].y;
    bots[i].steer(gx_dx, gx_dy, W_SEEK * steer_gain);
    bots[i].steer(mid_x - bots[i].x, mid_y - bots[i].y, W_MID * lag_pull);
    // orbitalni vir podle charakteru patronu a jejich Fourierovy amplitudy
    bots[i].steer(-gx_dy, gx_dx, bots[i].p_swirl * (0.5 + 0.25 * constrain(p_flux / 4.0, -1.0, 1.0)));
    // slabý vliv 50Hz odchylky gridu na kresbu: symetricky rotující push bez DC posunu
    bots[i].steer(grid_g * cos(orbit_phase + float(i)*0.3), grid_g * sin(orbit_phase + float(i)*0.3), W_GRID + GACC);   // odchylka -> acc

    // zivy vitr z boxC: smerove vanuti + cestujici poryvy + citlivost podle planetarnich patronu
    float wproj = (bots[i].x * wind_vx + bots[i].y * wind_vy) * 0.012;
    float gust = 1.0 + wind_gust_amp * (0.55 * sin(orbit_phase * 14.0 - wproj) + 0.45 * sin(float(frame_no) * 0.045 + float(i) * 0.17));
    float sail = (0.65 + 0.55 * bots[i].p_spd) / max(0.5, bots[i].p_log);
    float w_mag = W_WIND * wind_strength * max(0.15, gust) * sail;
    float wturb = 0.22 * wind_gust_amp * cos(orbit_phase * 9.0 + wproj * 1.3 + float(i) * 0.11);
    bots[i].steer(wind_vx - wind_vy * wturb, wind_vy + wind_vx * wturb, w_mag);

    // měkké odrazování od okrajů
    if (bots[i].x < MARGIN)             bots[i].ax += (MARGIN - bots[i].x) * 0.035;
    if (bots[i].x > width  - MARGIN)    bots[i].ax -= (bots[i].x - (width  - MARGIN)) * 0.035;
    if (bots[i].y < MARGIN)             bots[i].ay += (MARGIN - bots[i].y) * 0.035;
    if (bots[i].y > height - MARGIN)    bots[i].ay -= (bots[i].y - (height - MARGIN)) * 0.035;

    bots[i].clampForce();
    bots[i].update();

    // kreslení: černá tuš na bílém pozadí; logaritmická dynamika stopy + 50Hz odchylka gridu
    float lx = bots[i].x - bots[i].px, ly = bots[i].y - bots[i].py;
    float ll = sqrt(lx*lx + ly*ly) + 0.0001;
    float dyn = log(1.0 + ll * 2.0);
    int ink = (int)constrain(24.0 * dyn * (1.0 + GACC * grid_g), 8, 255);
    float perp_x = -ly/ll * grid_g * GPOS;     // kmit kolmo ke směru tahu
    float perp_y =  lx/ll * grid_g * GPOS;
    stroke(0, 0, 0, ink);
    strokeWeight(0.35 + 0.35 * dyn * (1.0 + 0.5 * grid_g));
    line(bots[i].px, bots[i].py, bots[i].x + perp_x, bots[i].y + perp_y);
  }


  // uložit snímek jen pokud RENDER == true, nebo jednorázově mezerníkem
  if (RENDER) {
    saveFrame(FRAMES_DIR + "/frame_####.png");
  }
  if (save_one) {
    saveFrame("snap_####.png");
    save_one = false;
  }
  frame_no++;
  if (RENDER && frame_no >= TOTAL_FRAMES) exit();
}

void keyPressed() {
  if (key == ' ') {
    save_one = true;
  }
}
