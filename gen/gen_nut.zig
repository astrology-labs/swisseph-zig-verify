const std = @import("std");
const lib = @import("swephlib.zig");
const deltat = @import("deltat.zig");

extern "c" fn printf(format: [*:0]const u8, ...) c_int;

pub fn main() !void {
    const nuts = [_]i32{ 0, lib.SEMOD_NUT_IAU_1980, lib.SEMOD_NUT_IAU_CORR_1987, lib.SEMOD_NUT_IAU_2000A, lib.SEMOD_NUT_IAU_2000B, lib.SEMOD_NUT_WOOLARD };
    const jhs = [_]i32{ 0, lib.SEMOD_JPLHORA_1, lib.SEMOD_JPLHORA_2, lib.SEMOD_JPLHORA_3 };
    const biass = [_]i32{ 0, lib.SEMOD_BIAS_NONE, lib.SEMOD_BIAS_IAU2000, lib.SEMOD_BIAS_IAU2006 };
    const sidts = [_]i32{ 0, lib.SEMOD_SIDT_IAU_1976, lib.SEMOD_SIDT_IAU_2006, lib.SEMOD_SIDT_IERS_CONV_2010, lib.SEMOD_SIDT_LONGTERM };
    const iflags = [_]i32{ 0, lib.SEFLG_JPLHOR_APPROX, lib.SEFLG_SPEED, lib.SEFLG_JPLHOR_APPROX | lib.SEFLG_SPEED };
    const Js = [_]f64{
        2451545.0,
        2451545.0 + 36525.0 * -300,
        2451545.0 + 36525.0 * -100,
        2451545.0 + 36525.0 * -76,
        2451545.0 + 36525.0 * -30,
        2451545.0 + 36525.0 * -2,
        2451545.0 + 36525.0 * -1,
        2451545.0 + 36525.0 * 1,
        2451545.0 + 36525.0 * 2,
        2451545.0 + 36525.0 * 30,
        2451545.0 + 36525.0 * 74,
        2451545.0 + 36525.0 * 76,
        2451545.0 + 36525.0 * 100,
        2451545.0 + 36525.0 * 200,
        2451545.0 + 36525.0 * 240,
        2451545.0 + 36525.0 * 260,
        2451545.0 + 36525.0 * 343,
        2451545.0 + 36525.0 * 500,
        2378131.5,
        2378131.6,
        2525323.4,
        2525323.5,
        lib.HORIZONS_TJD0_DPSI_DEPS_IAU1980,
    };
    const vecs = [_][3]f64{
        .{ 1, 0, 0 }, .{ 0, 1, 0 }, .{ 0, 0, 1 }, .{ 0.3, -0.5, 0.8 }, .{ 0.52, 0.61, 0.6 },
    };

    var dctx = deltat.DeltatCtx{};

    // B: swi_nutation
    for (Js) |J| {
        for (nuts) |nut| {
            for (jhs) |jh| {
                for (0..3) |fl_idx| {
                    const fl = iflags[fl_idx];
                    const models = lib.AstroModels{ .nut = nut, .jplhora = jh };
                    var nutlo: [2]f64 = undefined;
                    _ = lib.swi_nutation(J, fl, &nutlo, models, null);
                    _ = printf("B %.17g %d %d %d -> %.17g %.17g\n", J, fl, nut, jh, nutlo[0], nutlo[1]);
                }
            }
        }
    }
    // O: swi_bias
    for (Js) |J| {
        for (vecs) |vec| {
            var idir: i32 = 1;
            while (idir >= 0) : (idir -= 1) {
                for (biass) |bias| {
                    for (jhs) |jh| {
                        for (iflags) |fl| {
                            const models = lib.AstroModels{ .bias = bias, .jplhora = jh };
                            var x: [6]f64 = .{ vec[0], vec[1], vec[2], 0.01, -0.02, 0.003 };
                            lib.swi_bias(&x, J, fl, idir != 0, models);
                            _ = printf("O %.17g %.17g %.17g %.17g %d %d %d %d -> %.17g %.17g %.17g %.17g %.17g %.17g\n", vec[0], vec[1], vec[2], J, fl, idir, bias, jh, x[0], x[1], x[2], x[3], x[4], x[5]);
                        }
                    }
                }
            }
        }
    }
    // X: swi_icrs2fk5
    {
        var idx: usize = 0;
        while (idx < Js.len) : (idx += 4) {
            for (vecs) |vec| {
                for (iflags) |fl| {
                    var idir: i32 = 1;
                    while (idir >= 0) : (idir -= 1) {
                        var x: [6]f64 = .{ vec[0], vec[1], vec[2], 0.01, -0.02, 0.003 };
                        lib.swi_icrs2fk5(&x, fl, idir != 0);
                        _ = printf("X %.17g %.17g %.17g %d %d -> %.17g %.17g %.17g %.17g %.17g %.17g\n", vec[0], vec[1], vec[2], fl, idir, x[0], x[1], x[2], x[3], x[4], x[5]);
                    }
                }
            }
        }
    }
    // Y: swe_sidtime0
    for (Js) |J| {
        for (sidts) |sidt| {
            const eps_vals = [_]f64{ 23.4392911, 0, 23.4360755 };
            const nut_vals = [_]f64{ -0.00385, -0.00385, 0.0 };
            // k 0..2 mapping
            for (0..3) |k| {
                var epsin: f64 = undefined;
                var nutin: f64 = undefined;
                if (k == 0) {
                    epsin = 23.4392911;
                    nutin = -0.00385;
                } else if (k == 1) {
                    epsin = 0;
                    nutin = -0.00385;
                } else {
                    epsin = 23.4360755;
                    nutin = 0.0;
                }
                _ = eps_vals;
                _ = nut_vals; // keep arrays for parity
                const models = lib.AstroModels{ .sidt = sidt };
                const st = lib.swe_sidtime0(J, epsin, nutin, models, &dctx, null);
                _ = printf("Y %.17g %.17g %.17g %d -> %.17g\n", J, epsin, nutin, sidt, st);
            }
        }
    }
    // Z: swe_sidtime
    {
        const start: f64 = 625000.2;
        const end: f64 = 2818000.8;
        const step: f64 = 50003.0;
        const n: i64 = @intFromFloat((end - start) / step);
        var kk: i64 = 0;
        while (kk <= n) : (kk += 1) {
            const tjd = start + @as(f64, @floatFromInt(kk)) * step;
            for (sidts) |sidt| {
                const models = lib.AstroModels{ .sidt = sidt };
                const st = lib.swe_sidtime(tjd, models, &dctx, null);
                _ = printf("Z %.17g %d -> %.17g\n", tjd, sidt, st);
            }
        }
        const tjd = lib.J2000;
        for (sidts) |sidt| {
            const models = lib.AstroModels{ .sidt = sidt };
            const st = lib.swe_sidtime(tjd, models, &dctx, null);
            _ = printf("Z %.17g %d -> %.17g\n", tjd, sidt, st);
        }
    }
}
