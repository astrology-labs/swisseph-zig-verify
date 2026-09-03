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

fn oneX(tjd_ut: f64, ipl: i32, iflag: i32, swed: *sweph.Swed, models: lib.AstroModels, dctx: *deltat.DeltatCtx) void {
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

    const stars = [_][]const u8{
        "Spica",           "spica",     ",alVir",   "sirius", "Sirius",  ",alCMa",
        "aldebaran,alTau", "Aldebaran", "1",        "2",      "3",       "10",
        "100",             "sir%",      "Achernar", "alPsc",  "Boulder",
    };
    const dates = [_]f64{ 2451545.0, 2433282.42345905, 2400000.2, 2460000.2, 2000000.2 };
    const xflags = [_]i32{
        0,         4,        2,      1,
        2 | 256,   2 | 2048, 2 | 32, 2 | 64,
        2 | 16,    2 | 1024, 2 | 8,  2 | 16384,
        2 | 65536, 4 | 16,
    };

    sweph.swe_set_ephe_path("../ephe", &swed, &models, &dctx, null);
    sweph.swe_set_jpl_file("../ephe/de406.eph", &swed, &models, &dctx);
    _ = printf("j ../ephe/de406.eph\n");

    // swe_fixstar2 over stars/dates/flags
    for (stars) |star_in| {
        for (dates) |tjd| {
            for (xflags) |fl| {
                var xx: [6]f64 = [_]f64{0} ** 6;
                var serr: [256]u8 = [_]u8{0} ** 256;
                var star_buf: [256]u8 = [_]u8{0} ** 256;
                @memcpy(star_buf[0..star_in.len], star_in);
                star_buf[star_in.len] = 0;
                const retflag = sweph.swe_fixstar2(star_buf[0..], tjd, fl, &xx, &swed, models, &dctx, &serr);
                _ = printf("x '%s' %.17g %d -> %d", star_in.ptr, tjd, @as(c_int, fl), @as(c_int, retflag));
                for (xx) |v| _ = printf(" %.17g", v);
                const out_star = std.mem.sliceTo(&star_buf, 0);
                _ = printf(" '%s'", out_star.ptr);
                const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
                prSerr(serr[0..serr_len]);
            }
        }
    }
    // swe_fixstar2_mag
    for (stars) |star_in| {
        var mag: f64 = 0;
        var serr: [256]u8 = [_]u8{0} ** 256;
        var star_buf: [256]u8 = [_]u8{0} ** 256;
        @memcpy(star_buf[0..star_in.len], star_in);
        star_buf[star_in.len] = 0;
        const retflag = sweph.swe_fixstar2_mag(star_buf[0..], &mag, &swed, &serr);
        const out_star = std.mem.sliceTo(&star_buf, 0);
        _ = printf("y '%s' -> %d %.17g '%s'", star_in.ptr, @as(c_int, retflag), mag, out_star.ptr);
        const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
        prSerr(serr[0..serr_len]);
    }
    // old swe_fixstar path
    for (stars) |star_in| {
        for (dates[0..3]) |tjd| {
            for (xflags[0..4]) |fl| {
                var xx: [6]f64 = [_]f64{0} ** 6;
                var serr: [256]u8 = [_]u8{0} ** 256;
                var star_buf: [256]u8 = [_]u8{0} ** 256;
                @memcpy(star_buf[0..star_in.len], star_in);
                star_buf[star_in.len] = 0;
                const retflag = sweph.swe_fixstar(star_buf[0..], tjd, fl, &xx, &swed, models, &dctx, &serr);
                _ = printf("z '%s' %.17g %d -> %d", star_in.ptr, tjd, @as(c_int, fl), @as(c_int, retflag));
                for (xx) |v| _ = printf(" %.17g", v);
                const out_star = std.mem.sliceTo(&star_buf, 0);
                _ = printf(" '%s'", out_star.ptr);
                const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
                prSerr(serr[0..serr_len]);
            }
        }
    }
    // star-based ayanamshas (S/Q kinds)
    {
        const sidmodes = [_]i32{ 27, 28, 29, 39, 35, 17, 40, 30, 36, 31, 32, 33 };
        const adates = [_]f64{ 2451545.0, 2460000.2, 626000.2, 2000000.2 };
        const aflags = [_]i32{ 0, 64, 256, 4, 2 };
        for (sidmodes) |mode| {
            sweph.swe_set_sid_mode(mode, 0, 0, &swed, &models);
            _ = printf("L %d %.17g %.17g\n", @as(c_int, mode), @as(f64, 0.0), @as(f64, 0.0));
            for (adates) |tjd| {
                for (aflags) |fl| {
                    var mag: f64 = 0;
                    var serr: [256]u8 = [_]u8{0} ** 256;
                    const retflag = sweph.swe_get_ayanamsa_ex(tjd, fl, &mag, &swed, models, &dctx, &serr);
                    _ = printf("S %.17g %d -> %d %.17g", tjd, @as(c_int, fl), @as(c_int, retflag), mag);
                    const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
                    prSerr(serr[0..serr_len]);
                }
            }
        }
    }
    // epheflag-switch exercises after star work
    oneX(2451545.0, 0, 4, &swed, models, &dctx);
    oneX(2451545.0, 0, 1, &swed, models, &dctx);
}
