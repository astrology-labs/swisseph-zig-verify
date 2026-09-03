const std = @import("std");
const sweph = @import("../sweph.zig");
const lib = @import("../swephlib.zig");
const deltat = @import("../deltat.zig");

extern "c" fn printf(format: [*:0]const u8, ...) c_int;

pub fn main() !void {
    var swed = sweph.Swed{};
    var dctx = deltat.DeltatCtx{};
    var models = lib.AstroModels{};

    const ipls = [_]i32{ 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 12, 14, 11, 13 };
    const iflags = [_]i32{
        4,
        4 | 256,
        4 | 128,
        4 | 256 | 2048,
        4 | 256 | 4096,
        4 | 8192,
        4 | 32,
        4 | 64,
        4 | 16,
        4 | 1024,
        4 | 512,
        4 | 8,
        4 | 16384,
        4 | 256 | 8,
        4 | 256 | 64 | 32 | 4096 | 2048,
        2,
        2 | 256,
        2 | 128,
        2 | 256 | 2048,
        2 | 256 | 4096,
        2 | 8192,
        2 | 32,
        2 | 64,
        2 | 16,
        2 | 1024,
        2 | 512,
        2 | 8,
        2 | 16384,
        2 | 256 | 8,
        2 | 256 | 64 | 32 | 4096 | 2048,
    };
    const start: f64 = 626000.2;
    const end: f64 = 2817000.8;
    const step: f64 = 846.8;
    const n: i64 = @intFromFloat((end - start) / step);

    sweph.swe_set_ephe_path("../ephe", &swed, &models, &dctx, null);

    var kk: i64 = 0;
    while (kk <= n) : (kk += 1) {
        const tjd_ut = start + @as(f64, @floatFromInt(kk)) * step;
        for (ipls) |ipl| {
            for (iflags) |ifl| {
                var xx: [6]f64 = [_]f64{0} ** 6;
                var serr: [256]u8 = [_]u8{0} ** 256;
                const retflag = sweph.swe_calc_ut(tjd_ut, ipl, ifl, &xx, &swed, models, &dctx, &serr);
                _ = printf("U %d %.17g %d -> %d", ipl, tjd_ut, ifl, retflag);
                for (xx) |v| _ = printf(" %.17g", v);
                const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
                _ = printf(
                    " serr='",
                );
                for (serr[0..serr_len]) |c| {
                    if (c == '\n') _ = printf("\\n") else _ = printf("%c", @as(c_int, c));
                }
                _ = printf("'\n");
            }
        }
    }
    {
        const edges = [_]f64{
            2451545.0,      2437846.5,          2378131.5,       2525323.5,
            625000.5 - 0.3, 625000.5 - 0.3 - 1, 2818000.5 + 0.3, 2818000.5 + 0.3 + 1,
        };
        for (edges) |tjd_ut| {
            for (ipls) |ipl| {
                for (iflags) |ifl| {
                    var xx: [6]f64 = [_]f64{0} ** 6;
                    var serr: [256]u8 = [_]u8{0} ** 256;
                    const retflag = sweph.swe_calc_ut(tjd_ut, ipl, ifl, &xx, &swed, models, &dctx, &serr);
                    _ = printf("U %d %.17g %d -> %d", ipl, tjd_ut, ifl, retflag);
                    for (xx) |v| _ = printf(" %.17g", v);
                    const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
                    _ = printf(
                        " serr='",
                    );
                    for (serr[0..serr_len]) |c| {
                        if (c == '\n') _ = printf("\\n") else _ = printf("%c", @as(c_int, c));
                    }
                    _ = printf("'\n");
                }
            }
        }
    }
}
