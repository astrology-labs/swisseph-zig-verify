const std = @import("std");
const swecl = @import("../swecl.zig");
const sweph = @import("../sweph.zig");
const lib = @import("../swephlib.zig");
const deltat = @import("../deltat.zig");

extern "c" fn printf(format: [*:0]const u8, ...) c_int;

pub fn main() !void {
    var swed = sweph.Swed{};
    var dctx = deltat.DeltatCtx{};
    var models = lib.AstroModels{};
    var ctx = swecl.SweclCtx{};

    // sweep 1: swe_refrac
    {
        const alts = [_]f64{ -90, -60.7, -40.33, -20.11, -5.2, -5, -4.99, -4.3285, -2, 0, 0.5, 5.11, 7.31, 14.999, 15, 15.01, 30, 60, 89.89158, 89.9225, 89.99, 90 };
        const pres = [_]f64{ 0, 970, 1013.25, 1050 };
        const temps = [_]f64{ -30, -10, 0, 15, 40 };
        for (alts) |alt| {
            for (pres) |pr| {
                for (temps) |tp| {
                    for (0..2) |fl| {
                        const ret = swecl.swe_refrac(alt, pr, tp, @intCast(fl));
                        _ = printf("r %.17g %.17g %.17g %d -> %.17g\n", alt, pr, tp, @as(c_int, @intCast(fl)), ret);
                    }
                }
            }
        }
    }

    // sweep 2: swe_refrac_extended
    {
        const alts = [_]f64{ -30, -15, -11, -10.5, -10, -9, -5, -1, 0, 0.5, 2, 10, 30, 60, 89, 89.5, 90, 91, 120, 179, 180 };
        const galt = [_]f64{ -500, 0, 10, 100, 5000, 25000 };
        const pres = [_]f64{ 900, 1013.25, 1050 };
        const temps = [_]f64{ -20, 10, 35 };
        const lapses = [_]f64{ 0.0065, 0.0, 0.01, 0.0342 };
        for (lapses) |lap| {
            swecl.swe_set_lapse_rate(lap, &ctx);
            _ = printf("l %.17g\n", lap);
            for (alts) |alt| {
                for (galt) |ga| {
                    for (pres) |pr| {
                        for (temps) |tp| {
                            for (0..2) |fl| {
                                var dret: [4]f64 = [_]f64{0} ** 4;
                                _ = printf("e %.17g %.17g %.17g %.17g %d", alt, ga, pr, tp, @as(c_int, @intCast(fl)));
                                _ = printf(" ->");
                                const ret = swecl.swe_refrac_extended(alt, ga, pr, tp, lap, @intCast(fl), &dret);
                                _ = printf(" %.17g", ret);
                                for (dret) |v| _ = printf(" %.17g", v);
                                _ = printf("\n");
                            }
                        }
                    }
                }
            }
        }
    }

    // sweep 3: swe_azalt + swe_azalt_rev, SE_EQU2HOR / SE_HOR2EQU only
    {
        const jduts = [_]f64{ 2451544.5, 2451545.0, 2458000.5, 2415020.0, 2469000.5, 2400000.5 };
        const sites = [_][3]f64{
            .{ 0, 0, 0 },     .{ 13.5, 52.5, 40 }, .{ -74.0, 40.7, 10 },
            .{ 180, -65, 0 }, .{ 0, 65, 0 },       .{ 90, -33.9, 1200 },
        };
        const rads = [_][2]f64{
            .{ 0, 0 },        .{ 90, 0 },        .{ 180, 0 },       .{ 270, 0 },
            .{ 100.5, 23.4 }, .{ 250.1, -15.2 }, .{ 359.99, 89.5 }, .{ 359.99, -89.5 },
            .{ 0.01, 45 },    .{ 200, -45 },
        };
        const azalts = [_][2]f64{
            .{ 0, 0 },      .{ 180, 0 },   .{ 270, 10 },      .{ 90, 45 }, .{ 359.9, -5 },
            .{ 45, 89.99 }, .{ 225, -30 }, .{ 359.99, 0.01 },
        };
        const presses = [_]f64{ 0, 1013.25 };
        const temps = [_]f64{ 10, 25 };

        // Need ephe for sidtime; ensure with dummy init
        sweph.swe_set_ephe_path("../ephe", &swed, &models, &dctx, null);

        for (jduts) |tjd| {
            for (sites) |site| {
                for (presses) |pr| {
                    for (temps) |tp| {
                        var geopos: [3]f64 = .{ site[0], site[1], site[2] };
                        // equatorial -> horizon
                        for (rads) |rd| {
                            var xin: [3]f64 = .{ rd[0], rd[1], 0 };
                            var xaz: [3]f64 = undefined;
                            _ = printf("o %.17g %d %.17g %.17g %.17g %.17g %.17g", tjd, @as(c_int, 1), geopos[0], geopos[1], geopos[2], pr, tp);
                            _ = printf(" %.17g %.17g", xin[0], xin[1]);
                            _ = printf(" ->");
                            swecl.swe_azalt(tjd, 1, &geopos, pr, tp, &xin, &xaz, &swed, models, &dctx, &ctx);
                            for (xaz) |v| _ = printf(" %.17g", v);
                            _ = printf("\n");
                        }
                        // horizon -> equatorial
                        for (azalts) |az| {
                            var xin: [3]f64 = .{ az[0], az[1], 0 };
                            var xout: [2]f64 = undefined;
                            _ = printf("b %.17g %d %.17g %.17g %.17g", tjd, @as(c_int, 1), geopos[0], geopos[1], geopos[2]);
                            _ = printf(" %.17g %.17g", xin[0], xin[1]);
                            _ = printf(" ->");
                            swecl.swe_azalt_rev(tjd, 1, &geopos, &xin, &xout, &swed, models, &dctx);
                            for (xout) |v| _ = printf(" %.17g", v);
                            _ = printf("\n");
                        }
                    }
                }
            }
        }
    }
}
