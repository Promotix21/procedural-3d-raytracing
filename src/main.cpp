// p3rt: draws a procedural 3D world with rays, on the processor.
#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <iostream>
#include "camera.hpp"
#include "render.hpp"
#include "world.hpp"

using namespace p3;

static const char* kHelp =
    "p3rt still  CONFIG OUT.png [options]    one picture\n"
    "p3rt frames CONFIG OUTDIR  [options]    a range of frames as PNG files; finished files are skipped\n"
    "p3rt stream CONFIG         [options]    frames as PPM on standard output, for FFmpeg\n"
    "p3rt path   CONFIG OUT.csv [options]    the camera path, frame by frame, with its distance to the nearest surface\n"
    "p3rt info   CONFIG                      triangle count and build time\n\n"
    "options\n"
    "  --mode path|ray|raster|clay|wire|depth   how to draw (path)\n"
    "  --size 640x360   --spp 32   --bounces 5  --denoise   --exposure 1.0\n"
    "  --time SECONDS                           still: moment on the camera path (0)\n"
    "  --frames A-B     --fps 24                frames, stream: range (the whole path)\n"
    "  --threads N      --seed N                results do not depend on the number of threads\n"
    "  --set key=value                          change one value of the configuration\n";

int main(int argc, char** argv) {
    std::ios::sync_with_stdio(false);
    if (argc < 3 || !std::strcmp(argv[1], "--help")) { std::fputs(kHelp, stderr); return argc < 2 ? 2 : std::strcmp(argv[1], "--help") ? 2 : 0; }
    try {
        const std::string command = argv[1]; std::string out, error; RenderSettings s; Config c; float time = 0, fps = 24; int first = 0, last = -1;
        if (!c.load(argv[2], &error)) throw std::runtime_error(error);
        for (int i = 3; i < argc; ++i) {
            std::string a = argv[i]; auto value = [&] { if (++i >= argc) throw std::runtime_error(a + " needs a value"); return std::string(argv[i]); };
            if (a == "--mode") { std::string m = value(); const char* names[] = {"raster", "ray", "path", "clay", "wire", "depth"}; int k = 0; while (k < 6 && m != names[k]) ++k; if (k == 6) throw std::runtime_error("unknown mode " + m); s.mode = Mode(k); }
            else if (a == "--size") { if (std::sscanf(value().c_str(), "%dx%d", &s.width, &s.height) != 2 || s.width < 1 || s.height < 1 || s.width > 16384 || s.height > 16384) throw std::runtime_error("--size needs WIDTHxHEIGHT"); }
            else if (a == "--spp") s.samples = std::stoi(value()); else if (a == "--bounces") s.bounces = std::stoi(value()); else if (a == "--threads") s.threads = std::stoi(value());
            else if (a == "--seed") s.seed = std::stoull(value()); else if (a == "--exposure") s.exposure = std::stof(value()); else if (a == "--denoise") s.denoise = true;
            else if (a == "--time") time = std::stof(value()); else if (a == "--fps") fps = std::stof(value());
            else if (a == "--frames") { std::string v = value(); if (std::sscanf(v.c_str(), "%d-%d", &first, &last) < 2) last = first = std::stoi(v); }
            else if (a == "--set") { std::string v = value(); size_t e = v.find('='); if (e == std::string::npos) throw std::runtime_error("--set needs key=value"); c.set(v.substr(0, e), v.substr(e + 1)); }
            else if (a.rfind("--", 0) == 0) throw std::runtime_error("unknown option " + a); else out = a;
        }
        auto t0 = std::chrono::steady_clock::now(); World world(c); CameraPath path(c); s.exposure *= c.number("exposure", 1);
        for (auto& k : c.unused()) std::fprintf(stderr, "warning: '%s' is not a known setting\n", k.c_str());
        if (last < 0) last = int(path.duration() * fps + 0.5f) - 1;
        auto draw = [&](float t, RenderStats* st) { auto tris = world.at(t); Bvh bvh; if (s.mode != Mode::Raster) bvh.build(tris); Image im = render(world, tris, bvh, path.camera(t), t, s, st); toneMap(im, s.exposure); return im; };
        if (command == "info") {
            auto tris = world.at(0); Bvh b; auto t1 = std::chrono::steady_clock::now(); b.build(tris); auto ms = [](auto d) { return std::chrono::duration<double, std::milli>(d).count(); };
            std::printf("triangles %zu\ntree nodes %zu\nworld built in %.0f ms\ntree built in %.0f ms\ncamera path %.1f s\n", tris.size(), b.nodeCount(), ms(t1 - t0), ms(std::chrono::steady_clock::now() - t1), path.duration());
        } else if (command == "still") {
            if (out.empty()) throw std::runtime_error("still needs an output file");
            RenderStats st; Image im = draw(time, &st); if (!writePng(im, out)) throw std::runtime_error("cannot write " + out);
            std::fprintf(stderr, "%s  %dx%d  %.2f s  %.1f million rays\n", out.c_str(), s.width, s.height, st.seconds, st.rays / 1e6);
        } else if (command == "frames") {
            if (out.empty()) throw std::runtime_error("frames needs an output folder");
            std::filesystem::create_directories(out);
            for (int f = first; f <= last; ++f) {
                char name[32]; std::snprintf(name, sizeof name, "/f%05d.png", f); std::string file = out + name, part = file + ".part"; if (std::filesystem::exists(file)) continue;
                RenderStats st; if (!writePng(draw(f / fps, &st), part)) throw std::runtime_error("cannot write " + part); std::filesystem::rename(part, file);  // a file appears only when it is complete
                std::fprintf(stderr, "frame %d of %d-%d  %.2f s\n", f, first, last, st.seconds);
            }
        } else if (command == "stream") { for (int f = first; f <= last; ++f) if (!writePpm(draw(f / fps, nullptr), stdout)) return 1; }
        else if (command == "path") {
            std::FILE* f = std::fopen(out.c_str(), "w"); if (!f) throw std::runtime_error("cannot write " + out); std::fprintf(f, "frame,seconds,eye_x,eye_y,eye_z,target_x,target_y,target_z,fov,clearance\n"); float least = 1e30f; int at = 0;
            for (int i = first; i <= last; ++i) { float t = i / fps; CameraKey k = path.at(t); Bvh b; b.build(world.at(t)); float d = clearance(b, k.eye); if (d < least) { least = d; at = i; } std::fprintf(f, "%d,%.4f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.2f,%.3f\n", i, t, k.eye.x, k.eye.y, k.eye.z, k.target.x, k.target.y, k.target.z, k.fov, std::min(d, 9999.f)); }
            std::fclose(f); std::fprintf(stderr, "%d frames, closest surface %.2f at frame %d\n", last - first + 1, least, at);
        } else { std::fputs(kHelp, stderr); return 2; }
    } catch (const std::exception& e) { std::fprintf(stderr, "error: %s\n", e.what()); return 1; }
}
