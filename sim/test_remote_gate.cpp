// Thử bộ lọc lệnh từ xa trên PC:  g++ -std=c++17 -Iinclude sim/test_remote_gate.cpp -o /tmp/t && /tmp/t
#include <cstdio>
#include <string>
#include <vector>
#include "remote_gate.h"
static int bad = 0;
static void t(const char* url, RemoteAccess want) {
  std::string u = url, path = u.substr(0, u.find('?'));
  std::vector<std::string> k, v;
  size_t i = u.find('?');
  while (i != std::string::npos) {
    size_t e = u.find('&', i + 1);
    std::string s = u.substr(i + 1, e == std::string::npos ? e : e - i - 1);
    size_t q = s.find('=');
    k.push_back(s.substr(0, q)); v.push_back(q == std::string::npos ? "" : s.substr(q + 1));
    i = e;
  }
  std::vector<const char*> kp, vp;
  for (auto& x : k) kp.push_back(x.c_str());
  for (auto& x : v) vp.push_back(x.c_str());
  RemoteAccess r = remoteAccess(path.c_str(), kp.data(), vp.data(), (int)k.size());
  if (r != want) { printf("SAI %s -> %d, cần %d\n", url, (int)r, (int)want); bad++; }
}
static void ok(bool c, const char* n) { if (!c) { printf("SAI %s\n", n); bad++; } }
int main() {
  using A = RemoteAccess;
  for (auto u : {"/", "/ldr", "/pump", "/data?ns=1&m=1", "/ina", "/pins", "/params?m=0", "/ldrdata", "/ldrparams", "/pumpdata"}) t(u, A::READ);
  for (auto u : {"/estop", "/cmd?m=0&stop=1", "/ldrcmd?track=0&all=1", "/ldrcmd?track=0&m=1", "/pumpcmd?on=0"}) t(u, A::STOP);
  for (auto u : {"/cmd?m=1&target=12.5", "/cmd?jog=-5&m=0", "/ldrcmd?track=1&m=1", "/ldrcmd?track=1&all=1", "/pumpcmd?on=1"}) t(u, A::CTRL);
  for (auto u : {"/cmd", "/cmd?m=0", "/cmd?m=2&target=1", "/cmd?man=0.9&start=1&s=1", "/cmd?man=off", "/cmd?tune=1", "/cmd?zero=1", "/cmd?home=2", "/cmd?recal=100",
                 "/cmd?cal=1", "/cmd?calrun=0.5", "/cmd?mode=0", "/cmd?stop=1&target=90", "/cmd?target=1&jog=90", "/cmd?target=1&target=900", "/cmd?target=5&tune=1",
                 "/pumpcmd", "/pumpcmd?on=2", "/ldrcmd?track=x", "/set?kp=1", "/limset?en=0", "/ldrset?max=900&save=1", "/inaset?reset=1", "/luxset?k=100",
                 "/wifi", "/wificonnect", "/wififorget", "/cloud", "/cloudset?ctl=1", "/cloudstatus", "/ota", "/pid", "/enc", "/encreset", "/khonco", "/DATA", "//"}) t(u, A::DENY);
  float a;
  ok(remoteAngle("-12.5", a) && a == -12.5f, "góc");
  for (auto s : {"", "abc", "nan", "inf", "12x", "1e99", " "}) ok(!remoteAngle(s, a), s);
  ok(remoteFresh(10000, 9000, 5000), "mới"); ok(!remoteFresh(10000, 4000, 5000), "cũ"); ok(!remoteFresh(10000, 0, 5000), "0");
  ok(remoteFresh(500, 4294967000u, 5000), "tràn số"); ok(!remoteFresh(1000, 9000, 5000), "tương lai");
  printf(bad ? "%d lỗi\n" : "OK\n", bad);
  return bad != 0;
}
