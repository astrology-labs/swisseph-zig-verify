const std = @import("std");
const sweph = @import("../sweph.zig");
const lib = @import("../swephlib.zig");
const deltat = @import("../deltat.zig");

extern "c" fn printf(format: [*:0]const u8, ...) c_int;

fn prSerr(serr: []const u8) void {
    _ = printf(
        " serr='",
    );
    for (serr) |c| {
        if (c == '\n') _ = printf("\\n") else _ = printf("%c", @as(c_int, c));
    }
    _ = printf("'\n");
}

fn genAyaKind(kind: u8, iflag: i32, swed: *sweph.Swed, models: *lib.AstroModels, dctx: *deltat.DeltatCtx) void {
    const dates = [_]f64{
        626000.2,  640000.2,  1000000.2,        1500000.2, 2000000.2,
        2400000.2, 2415020.0, 2433282.42345905, 2451545.0, 2460000.2,
        2500000.2, 2600000.2, 2700000.2,        2817000.8,
    };
    for (dates) |d| {
        var daya: f64 = 0;
        var serr: [256]u8 = [_]u8{0} ** 256;
        var retflag: i32 = 0;
        if (kind == 'S') {
            retflag = sweph.swe_get_ayanamsa_ex(d, iflag, &daya, swed, models.*, dctx, &serr);
        } else {
            retflag = sweph.swe_get_ayanamsa_ex_ut(d, iflag, &daya, swed, models.*, dctx, &serr);
        }
        _ = printf("%c %.17g %d -> %d %.17g", @as(c_int, kind), d, iflag, retflag, daya);
        const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
        prSerr(serr[0..serr_len]);
    }
}

pub fn main() !void {
    var swed = sweph.Swed{};
    var dctx = deltat.DeltatCtx{};
    var models = lib.AstroModels{};

    const sidmodes = [_]i32{
        0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16,
        18, 19, 20, 21, 22, 23, 24, 25, 26, 34, 37, 38, 41, 42, 43, 44, 45,
        46,
    };
    const aya_iflags = [_]i32{
        0,
        64,
        256,
        32,
        4,
        2,
        2 | 64,
    };

    sweph.swe_set_ephe_path("../ephe", &swed, &models, &dctx, null);

    for (sidmodes) |mode| {
        sweph.swe_set_sid_mode(mode, 0, 0, &swed, &models);
        _ = printf("L %d %.17g %.17g\n", mode, @as(f64, 0.0), @as(f64, 0.0));
        for (aya_iflags) |fl| {
            genAyaKind('S', fl, &swed, &models, &dctx);
            genAyaKind('Q', fl, &swed, &models, &dctx);
        }
    }

    {
        const usermodes = [_]i32{
            255,
            255 | 1024,
            255 | 256,
            255 | 512,
            255 | 2048,
            255 | 4096,
        };
        const t0s = [_]f64{ 1721057.5, 2433282.42345905, 1903396.8128654 };
        const ayans = [_]f64{ 0.0, 24.042044444, -3.2 };
        for (usermodes) |um| {
            for (0..t0s.len) |ti| {
                const t0 = t0s[ti];
                const ayan = ayans[ti];
                sweph.swe_set_sid_mode(um, t0, ayan, &swed, &models);
                _ = printf("L %d %.17g %.17g\n", um, t0, ayan);
                for (aya_iflags) |fl| {
                    genAyaKind('S', fl, &swed, &models, &dctx);
                    genAyaKind('Q', fl, &swed, &models, &dctx);
                }
            }
        }
    }

    {
        const bitmodes = [_]i32{
            0 | 8192,
            1 | 8192,
            43 | 8192,
            0 | 2048,
            9 | 2048,
            21 | 2048,
            0 | 8192 | 4096,
        };
        for (bitmodes) |mode| {
            sweph.swe_set_sid_mode(mode, 0, 0, &swed, &models);
            _ = printf("L %d %.17g %.17g\n", mode, @as(f64, 0.0), @as(f64, 0.0));
            for (aya_iflags) |fl| {
                genAyaKind('S', fl, &swed, &models, &dctx);
                genAyaKind('Q', fl, &swed, &models, &dctx);
            }
        }
    }

    {
        const ipls = [_]i32{ 0, 1, 2, 5, 9, 10, 12, 11, 13 };
        const calc_modes = [_]i32{
            0,
            1,
            6,
            9,
            18,
            20,
            34,
            21,
            255 | 512,
            255 | 256,
            255 | 2048,
            0 | 8192,
        };
        const calc_iflags = [_]i32{
            4,
            4 | 256,
            4 | 256 | 2048,
            4 | 32,
            4 | 64,
            4 | 16,
            2,
            2 | 256,
            2 | 128,
            2 | 256 | 2048,
            2 | 32,
            2 | 64,
        };
        const dates = [_]f64{
            626000.2,  1500000.2, 2000000.2, 2433282.42345905,
            2451545.0, 2460000.2, 2700000.2,
        };
        const SEFLG_SIDEREAL: i32 = 64 * 1024;
        for (calc_modes) |mode| {
            sweph.swe_set_sid_mode(mode, 0, 0, &swed, &models);
            _ = printf("L %d %.17g %.17g\n", mode, @as(f64, 0.0), @as(f64, 0.0));
            for (dates) |tjd_ut| {
                for (ipls) |ipl| {
                    for (calc_iflags) |fl| {
                        var xx: [6]f64 = [_]f64{0} ** 6;
                        var serr: [256]u8 = [_]u8{0} ** 256;
                        const retflag = sweph.swe_calc_ut(tjd_ut, ipl, SEFLG_SIDEREAL | fl, &xx, &swed, models, &dctx, &serr);
                        _ = printf("U %d %.17g %d -> %d", ipl, tjd_ut, SEFLG_SIDEREAL | fl, retflag);
                        for (xx) |v| _ = printf(" %.17g", v);
                        const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
                        prSerr(serr[0..serr_len]);
                    }
                }
            }
        }
    }
}
