// Mô phỏng motor DC + encoder để kiểm tra controller trên PC (không cần ESP32)
// Build:  g++ -O2 -std=c++17 -I../include sim.cpp ../src/controller.cpp -o sim && ./sim
#include "controller.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

struct Plant {
  // ω' = (K·(u - uC·sgn ω) - ω)/τ ; ma sát tĩnh uS ; encoder CPR ; dirSign: dây motor đảo hay không
  double K, tau, uC, uS; int cpr; int dirSign;
  double th = 0, w = 0, load = 0;
  void step(double u, double dt) {
    const int N = 10; double h = dt / N;
    for (int i = 0; i < N; i++) {
      double uu = u * dirSign + load;
      if (w == 0 && std::fabs(uu) <= uS) continue;           // dính (ma sát tĩnh)
      double s = w != 0 ? (w > 0 ? 1 : -1) : (uu > 0 ? 1 : -1);
      double wn = w + h * (K * (uu - uC * s) - w) / tau;
      if (w != 0 && (wn > 0) != (w > 0) && std::fabs(uu) <= uS) wn = 0;  // đổi chiều khi lực yếu -> dừng
      w = wn; th += w * h;
    }
  }
  int32_t counts() const { return (int32_t)std::floor(th / 360.0 * cpr); }
};

struct Sim {
  Plant pl; Controller c; uint32_t ms = 0;
  Sim(Plant p, CtrlParams cp) : pl(p) { if (cp.cpr < 1) cp.cpr = pl.cpr; c.begin(cp); }
  void tick() {
    float u = c.update(pl.counts(), 0.001f, ms);
    if (c.params().invert) u = -u;
    u = std::round(u * 1023.0) / 1023.0;                     // PWM 10 bit
    pl.step(u, 0.001);
    ms++;
  }
  void run(int n) { for (int i = 0; i < n; i++) tick(); }
  void move(float deg, const char* label) {
    c.setTarget(deg);
    uint32_t id0 = c.metrics().id;
    for (int i = 0; i < 12000 && c.metrics().id == id0; i++) tick();
    const MoveMetrics& m = c.metrics();
    run(300);
    printf("  %-28s %7.1f -> %7.1f : tới đích %6.0f ms | vọt lố %5.2f° | sai số cuối %5.2f° | sau 0.3s: %6.2f°\n",
           label, m.from, m.to, m.settleMs, m.overshoot, m.finalErr, c.status().target - c.status().pos);
  }
};

static void scenario(const char* name, Plant p) {
  printf("\n===== %s (K=%.0f°/s, tau=%.0fms, ma sát tĩnh %.0f%%, động %.0f%%, dây %s) =====\n",
         name, p.K, p.tau * 1000, p.uS * 100, p.uC * 100, p.dirSign > 0 ? "thuận" : "đảo");

  // 1) PID thường với thông số project cũ
  {
    CtrlParams cp; cp.useProfile = false; cp.uMax = 200.f / 255.f;
    cp.invert = (p.dirSign > 0) ? false : true;  // giả sử chiều đã đúng
    Sim s(p, cp); s.run(200);
    printf(" [PID cũ, thông số cũ]\n");
    s.move(90, "90°"); s.move(180, "+90°"); s.move(-180, "-360°"); s.move(-170, "+10°");
  }
  // 2) Auto-tune rồi chạy chế độ Quỹ đạo + FF + PID
  for (int ag = 0; ag < 3; ag++) {
    CtrlParams cp;  // mặc định invert=true (có thể sai) -> auto-tune tự sửa
    Sim s(p, cp); s.run(200);
    s.c.startTune(ag);
    int t = 0;
    while (s.c.status().state == CtrlState::TUNE && t < 60000) { s.tick(); t++; }
    printf(" [Auto-tune mức %d] %.1f s | %s\n   %s\n", ag, t / 1000.0, s.c.status().msg, s.c.tuneReport());
    if (s.c.status().state != CtrlState::RUN) continue;
    float base = s.c.status().pos;
    s.move(base + 90, "90°"); s.move(base + 180, "+90°"); s.move(base - 180, "-360°");
    s.move(base - 170, "+10°"); s.move(base - 169, "+1°"); s.move(base + 1000, "+1169°");
    if (ag == 1) {
      CtrlParams q = s.c.params(); q.useProfile = false; s.c.setParams(q);
      printf("   (cùng thông số tune nhưng PID thường, không quỹ đạo)\n");
      s.move(base, "-1000°"); s.move(base + 90, "90°");
      q.useProfile = true; s.c.setParams(q);
      // nhiễu tải: đẩy motor bằng lực 30%
      s.move(base, "-90°");
      s.pl.load = 0.3; s.run(1500);
      printf("   Tải ngoài 30%% trong 1.5 s: lệch %.2f°\n", s.c.status().target - s.c.status().pos);
      s.pl.load = 0; s.run(1000);
    }
  }
}

int main() {
  scenario("Motor giảm tốc điển hình", Plant{1100, 0.04, 0.18, 0.24, 1332, +1});
  scenario("Motor chậm, quán tính lớn, dây đảo", Plant{600, 0.12, 0.25, 0.32, 1332, -1});
  scenario("Motor nhanh, ma sát nhỏ", Plant{2500, 0.025, 0.08, 0.12, 1332, +1});
  {
    printf("\n===== Kiểm tra bảo vệ: chiều motor sai, chưa tune =====\n");
    Plant p{1100, 0.04, 0.18, 0.24, 1332, +1};
    CtrlParams cp; cp.invert = true;  // sai chiều
    Sim s(p, cp); s.run(100); s.c.setTarget(90);
    int t = 0; while (s.c.status().state == CtrlState::RUN && t < 5000) { s.tick(); t++; }
    printf("  sau %d ms: %s (góc %.1f°)\n", t, s.c.status().msg, s.c.status().pos);
    Plant q{1100, 0.04, 0.18, 0.24, 1332, +1}; q.uS = 5; // motor kẹt
    CtrlParams c2; c2.invert = false; Sim s2(q, c2); s2.run(10); s2.c.startTune(1);
    t = 0; while (s2.c.status().state == CtrlState::TUNE && t < 20000) { s2.tick(); t++; }
    printf("  motor kẹt + auto-tune: %s\n", s2.c.status().msg);
  }
  {
    printf("\n===== Dò xung/vòng: motor hộp số khác (2000 xung/vòng) nhưng code đang để 1332 =====\n");
    Plant p{900, 0.05, 0.18, 0.24, 2000, +1};
    CtrlParams cp; cp.cpr = 1332; cp.invert = false;
    Sim s(p, cp); s.run(100);
    // a) quay tay đúng 1 vòng
    s.c.startCal();
    for (int i = 0; i < 1000; i++) { s.pl.th += 0.36; s.tick(); }
    printf("  quay tay 1 vòng: đếm được %d xung\n", s.c.status().calCounts);
    s.c.finishCal(1); s.run(50);
    printf("  -> cpr = %.1f | %s\n", s.c.params().cpr, s.c.status().msg);
    // b) dùng nút chạy chậm, quay khoảng 3 vòng, nhập 3
    s.c.startCal();
    double th0 = s.pl.th; int t = 0;
    while (s.pl.th - th0 < 3 * 360.0 && t < 60000) { s.c.calRun(0.4f); s.tick(); t++; }
    for (int i = 0; i < 500; i++) s.tick();   // ngừng gửi lệnh -> motor tự dừng sau 0.3 s
    printf("  chạy chậm: thực tế quay %.2f vòng, đếm %d xung, motor dừng: %s\n",
           (s.pl.th - th0) / 360.0, s.c.status().calCounts, s.pl.w == 0 ? "có" : "KHÔNG");
    s.c.finishCal((s.pl.th - th0) / 360.0 > 3.1 ? (s.pl.th - th0) / 360.0 : 3.0); s.run(50);
    printf("  -> cpr = %.1f\n", s.c.params().cpr);
    // c) auto-tune rồi quay 90° — kiểm tra góc thật của trục
    s.c.startTune(1); t = 0;
    while (s.c.status().state == CtrlState::TUNE && t < 60000) { s.tick(); t++; }
    printf("  auto-tune: %s\n", s.c.status().msg);
    double real0 = s.pl.th; float base = s.c.status().pos;
    s.move(base + 90, "90°");
    printf("  góc thật trục ra đã quay: %.2f° (mong muốn 90°)\n", s.pl.th - real0);
  }
  return 0;
}
