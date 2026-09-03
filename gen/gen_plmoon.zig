const std = @import("std");
const sweph = @import("../sweph.zig");
const lib = @import("../swephlib.zig");
const deltat = @import("../deltat.zig");

extern "c" fn printf(format: [*:0]const u8, ...) c_int;

fn one(tjd_ut: f64, ipl: i32, iflag: i32, swed: *sweph.Swed, models: lib.AstroModels, dctx: *deltat.DeltatCtx) void {
    var xx: [6]f64 = [_]f64{0} ** 6;
    var serr: [256]u8 = [_]u8{0} ** 256;
    const retflag = sweph.swe_calc_ut(tjd_ut, ipl, iflag, &xx, swed, models, dctx, &serr);
    _ = printf("U %d %.17g %d -> %d", ipl, tjd_ut, @as(c_int, iflag), @as(c_int, retflag));
    for (xx) |v| _ = printf(" %.17g", v);
    const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
    _ = printf(" serr='");
    for (serr[0..serr_len]) |c| {
        if (c == '\n') _ = printf("\\n") else _ = printf("%c", @as(c_int, c));
    }
    _ = printf("'\n");
}

fn oneName(ipl: i32, swed: *sweph.Swed, models: lib.AstroModels, dctx: *deltat.DeltatCtx) void {
    var s: [256]u8 = [_]u8{0} ** 256;
    var serr: [256]u8 = [_]u8{0} ** 256;
    const ret = sweph.swe_get_planet_name(ipl, &s, swed, models, dctx, &serr);
    const slen = std.mem.indexOfScalar(u8, &s, 0) orelse 0;
    _ = printf("pn %d -> %d '%s'\n", ipl, @as(c_int, ret), s[0..slen].ptr);
}

pub fn main() !void {
    var swed = sweph.Swed{};
    var dctx = deltat.DeltatCtx{};
    var models = lib.AstroModels{};
    sweph.swe_set_ephe_path("../ephe", &swed, &models, &dctx, null);

    const ipls = [_]i32{ 9401, 9402, 9501, 9502, 9503, 9504, 9505, 9601, 9602, 9603, 9604, 9605, 9606, 9607, 9608, 9701, 9702, 9703, 9704, 9705, 9801, 9802, 9803, 9804, 9805, 9806, 9807, 9808, 9901, 9902, 9903, 9904, 9905, 9599, 9699, 9799, 9899, 9999 };
    const cflags = [_]i32{ 4, 4 | 256, 2, 2 | 256, 2 | 256 | 2048, 2 | 64, 2 | 16, 2 | 1048576, 1, 1 | 256, 2 | 128, 2 | 128 | 2048, 2 | 8, 2 | 16384 };
    const dates = [_]f64{ 2451545.0, 2460000.2, 2000000.2, 626000.2, 1500000.2 };
    for (dates) |tjd_ut| {
        for (ipls) |ip| {
            for (cflags) |fl| {
                one(tjd_ut, ip, fl, &swed, models, &dctx);
            }
        }
    }
    {
        const cob_ipls = [_]i32{ 4, 5, 6, 7, 8, 9 };
        const cob_flags = [_]i32{ 2, 2 | 256, 4, 2 | 8, 2 | 16384 };
        for (dates) |tjd_ut| {
            for (cob_ipls) |ip| {
                for (cob_flags) |fl| {
                    one(tjd_ut, ip, 1048576 | fl, &swed, models, &dctx);
                }
            }
        }
    }
    {
        const oor_dates = [_]f64{ 100000.0, 3900000.0 };
        const oor_flags = [_]i32{ 2, 2 | 256, 4 };
        for (oor_dates) |d| {
            for (ipls) |ip| {
                for (oor_flags) |fl| {
                    one(d, ip, fl, &swed, models, &dctx);
                }
            }
        }
    }
    one(2451545.0, 9401, 2097152 | 32 | 131072 | 8 | 16, &swed, models, &dctx);
    one(2451545.0, 9999, 2097152 | 32 | 131072 | 8 | 16, &swed, models, &dctx);
    {
        const nipls = [_]i32{ 9401, 9402, 9501, 9502, 9503, 9504, 9505, 9601, 9602, 9603, 9604, 9605, 9606, 9607, 9608, 9701, 9702, 9703, 9704, 9705, 9801, 9802, 9803, 9804, 9805, 9806, 9807, 9808, 9901, 9902, 9903, 9904, 9905, 9599, 9699, 9799, 9899, 9999 };
        for (nipls) |ip| oneName(ip, &swed, models, &dctx);
    }
    one(2451545.0, 9401, 4, &swed, models, &dctx);
    one(2451545.0, 9401, 2, &swed, models, &dctx);
    one(2451545.0, 4, 2, &swed, models, &dctx);
    one(2451545.0, 4, 2 | 1048576, &swed, models, &dctx);
    sweph.swe_set_topo(13.5, 47.5, 300, &swed);
    _ = printf("v 13.5 47.5 300\n");
    {
        const tdates = [_]f64{ 2451545.0, 2460000.2 };
        const tflags = [_]i32{ 2 | 256 | 32768, 2 | 256 | 32768 | 2048 };
        const tipls = [_]i32{ 5, 9, 9401, 9501, 9999 };
        for (tdates) |d| {
            for (tipls) |ip| {
                for (tflags) |fl| {
                    one(d, ip, fl, &swed, models, &dctx);
                }
            }
        }
    }
}
