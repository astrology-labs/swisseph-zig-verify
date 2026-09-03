const std = @import("std");
const sweph = @import("../sweph.zig");
const lib = @import("../swephlib.zig");
const deltat = @import("../deltat.zig");

extern "c" fn printf(format: [*:0]const u8, ...) c_int;

fn prSerr(serr: []const u8) void {
    _ = printf(" serr='");
    for (serr) |c| {
        if (c == '\n') _ = printf("\\n") else _ = printf("%c", @as(c_int, c));
    }
    _ = printf("'\n");
}

fn one(tjd_ut: f64, ipl: i32, iflag: i32, swed: *sweph.Swed, models: lib.AstroModels, dctx: *deltat.DeltatCtx) void {
    var xx: [6]f64 = [_]f64{0} ** 6;
    var serr: [256]u8 = [_]u8{0} ** 256;
    const retflag = sweph.swe_calc_ut(tjd_ut, ipl, iflag, &xx, swed, models, dctx, &serr);
    _ = printf("U %d %.17g %d -> %d", ipl, tjd_ut, @as(c_int, iflag), @as(c_int, retflag));
    for (xx) |v| _ = printf(" %.17g", v);
    const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
    prSerr(serr[0..serr_len]);
}

pub fn main() !void {
    var swed = sweph.Swed{};
    var dctx = deltat.DeltatCtx{};
    var models = lib.AstroModels{};

    const ipls = [_]i32{ 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 14, 10, 11, 12, 13 };
    const iflags = [_]i32{
        1, // SEFLG_JPLEPH
        1 | 256, // JPLEPH|SPEED
        1 | 128, // SPEED3
        1 | 256 | 2048, // SPEED|EQUATORIAL (2048)
        1 | 4096, // XYZ
        1 | 64, // NONUT
        1 | 16, // TRUEPOS
        1 | 1024, // NOABERR
        1 | 512, // NOGDEFL
        1 | 262144, // JPLHOR (256*1024)
        1 | 524288, // JPLHOR_APPROX (512*1024)
        1 | 131072, // ICRS (128*1024)
        1 | 262144 | 256 | 2048, // JPLHOR|SPEED|EQUATORIAL
        4, // MOSEPH
        2, // SWIEPH
    };

    sweph.swe_set_ephe_path("../ephe", &swed, &models, &dctx, null);

    // --- de200 ---
    sweph.swe_set_jpl_file("../ephe/de200.eph", &swed, &models, &dctx);
    _ = printf("j ../ephe/de200.eph\n");
    {
        const dates = [_]f64{ 2305425.5, 2305424.5, 2305423.5, 2433282.42345905, 2451545.0, 2460000.2, 2524655.5, 2524656.5, 2524657.5 };
        for (dates) |tjd| {
            for (ipls) |ipl| {
                for (iflags) |ifl| {
                    one(tjd, ipl, ifl, &swed, models, &dctx);
                }
            }
        }
    }
    {
        const tjd_ut: f64 = 2451545.0;
        one(tjd_ut, 0, 4, &swed, models, &dctx);
        one(tjd_ut, 1, 1, &swed, models, &dctx);
    }

    // --- de406 ---
    sweph.swe_set_jpl_file("../ephe/de406.eph", &swed, &models, &dctx);
    _ = printf("j ../ephe/de406.eph\n");
    {
        const dates = [_]f64{ 625297.5, 625296.5, 625295.5, 626000.2, 1000000.2, 1500000.2, 2000000.2, 2451545.0, 2700000.2, 2817167.5, 2817168.5, 2817169.5 };
        for (dates) |tjd| {
            for (ipls) |ipl| {
                for (iflags) |ifl| {
                    one(tjd, ipl, ifl, &swed, models, &dctx);
                }
            }
        }
    }
    one(2451545.0, 0, 2, &swed, models, &dctx);
    one(2451545.0, 0, 1, &swed, models, &dctx);

    // --- de441 ---
    sweph.swe_set_jpl_file("../ephe/de441.eph", &swed, &models, &dctx);
    _ = printf("j ../ephe/de441.eph\n");
    {
        const dates = [_]f64{ 626000.2, 1000000.2, 1500000.2, 2000000.2, 2451545.0, 2460000.2, 2700000.2, 2817000.8 };
        for (dates) |tjd| {
            for (ipls) |ipl| {
                for (iflags) |ifl| {
                    one(tjd, ipl, ifl, &swed, models, &dctx);
                }
            }
        }
    }

    // --- topocentric with JPL ---
    sweph.swe_set_topo(13.5, 52.5, 50, &swed);
    _ = printf("v 13.5 52.5 50\n");
    {
        const dates = [_]f64{ 2451545.0, 2460000.2 };
        for (dates) |tjd| {
            one(tjd, 1, 1 | 32768, &swed, models, &dctx); // TOPOCTR =32*1024=32768
            one(tjd, 1, 1 | 32768 | 256, &swed, models, &dctx);
            one(tjd, 0, 1 | 32768 | 256, &swed, models, &dctx);
        }
    }
    // --- ayanamsa with JPLEPH ---
    {
        const dates = [_]f64{ 2451545.0, 2460000.2, 626000.2 };
        for (dates) |tjd| {
            var daya: f64 = 0;
            var serr: [256]u8 = [_]u8{0} ** 256;
            const retflag = sweph.swe_get_ayanamsa_ex_ut(tjd, 1, &daya, &swed, models, &dctx, &serr);
            _ = printf("Q %.17g %d -> %d %.17g", tjd, @as(c_int, 1), @as(c_int, retflag), daya);
            const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
            prSerr(serr[0..serr_len]);
        }
    }
}
