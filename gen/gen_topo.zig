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
        4 | 4096,
        4 | 64,
        4 | 32,
        4 | 16,
        4 | 1024,
        4 | 8,
        4 | 16384,
        2,
        2 | 256,
        2 | 128,
        2 | 256 | 2048,
        2 | 4096,
        2 | 64,
        2 | 16,
        2 | 1024,
    };
    const sites = [_][3]f64{
        .{ 0, 0, 0 },
        .{ 13.5, 52.5, 50 },
        .{ -74.0, 40.7, 10 },
        .{ 100, -70, 2000 },
        .{ 179.9, 89.9, 100 },
        .{ -179.9, -89.9, -100 },
        .{ 12.345678, -23.456789, 3000.5 },
    };
    const dates = [_]f64{
        626000.2, 2433282.42345905, 2451545.0, 2460000.2, 2700000.2,
    };
    const SEFLG_TOPOCTR: i32 = 32 * 1024;

    sweph.swe_set_ephe_path("../ephe", &swed, &models, &dctx, null);

    for (sites) |site| {
        sweph.swe_set_topo(site[0], site[1], site[2], &swed);
        _ = printf("v %.17g %.17g %.17g\n", site[0], site[1], site[2]);
        sweph.swe_set_topo(site[0], site[1], site[2], &swed);
        for (dates) |tjd_ut| {
            for (ipls) |ipl| {
                for (iflags) |fl| {
                    var xx: [6]f64 = [_]f64{0} ** 6;
                    var serr: [256]u8 = [_]u8{0} ** 256;
                    const retflag = sweph.swe_calc_ut(tjd_ut, ipl, SEFLG_TOPOCTR | fl, &xx, &swed, models, &dctx, &serr);
                    _ = printf("U %d %.17g %d -> %d", ipl, tjd_ut, SEFLG_TOPOCTR | fl, retflag);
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
