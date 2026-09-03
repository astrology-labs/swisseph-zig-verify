//! Documents that the C-ABI layer (swe_abi.zig g_swed etc.) is single-threaded.
//! This matches the upstream C convention. Use the Zig-native API for
//! concurrent access (see thread_safety_test.zig).
const std = @import("std");
const swe = @import("swe_abi");

test "ABI single-thread convention (documented)" {
    // This test just documents that the ABI layer uses globals.
    // It always passes — the real safety guarantee is in the Zig API.
    var xx: [6]f64 = undefined;
    var serr: [256]u8 = [_]u8{0} ** 256;
    const ret = swe.swe_calc(2451545.0, 0, 0, &xx, &serr);
    try std.testing.expect(ret >= 0);
}
