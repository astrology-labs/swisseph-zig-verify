const std = @import("std");
const sweph = @import("../sweph.zig");
const lib = @import("../swephlib.zig");
const deltat = @import("../deltat.zig");

extern "c" fn printf(format: [*:0]const u8, ...) c_int;

pub fn main() !void {
    var swed = sweph.Swed{};
    var dctx = deltat.DeltatCtx{};
    var models = lib.AstroModels{};

    const ipls = [_]i32{ 0, 1, 4 }; // SE_SUN, SE_MOON, SE_MARS
    const iflags = [_]i32{ 4, 4 | 256, 2, 2 | 256 }; // MOSEPH, MOSEPH|SPEED, SWIEPH, SWIEPH|SPEED
    const epochs = [_]f64{ 2451545.0, 2460000.2, 2433282.42345905, 2700000.2 };
    const offs = [_]f64{ -0.5, 0.25, 0.75, 1.5, 2.5, 2.75 };

    sweph.swe_set_ephe_path("../ephe", &swed, &models, &dctx, null);

    var m: i32 = 0;
    while (m < 2) : (m += 1) {
        const do_interp = m == 1;
        sweph.swe_set_interpolate_nut(do_interp, &swed);
        _ = printf("n %d\n", m);
        for (epochs) |ep| {
            for (offs) |off| {
                const tjd_ut = ep + off;
                for (ipls) |ipl| {
                    for (iflags) |ifl| {
                        var xx: [6]f64 = [_]f64{0} ** 6;
                        var serr: [256]u8 = [_]u8{0} ** 256;
                        const retflag = sweph.swe_calc_ut(tjd_ut, ipl, ifl, &xx, &swed, models, &dctx, &serr);
                        _ = printf("U %d %.17g %d -> %d", ipl, tjd_ut, @as(c_int, ifl), @as(c_int, retflag));
                        for (xx) |v| _ = printf(" %.17g", v);
                        _ = printf(" serr='");
                        const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
                        for (serr[0..serr_len]) |c| {
                            if (c == '\n') _ = printf("\\n") else _ = printf("%c", @as(c_int, c));
                        }
                        _ = printf("'\n");
                    }
                }
            }
        }
    }
}
