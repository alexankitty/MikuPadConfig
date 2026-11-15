//! The controller binding as MM+ PC play slots: 1.0.6 per-button functions
//! (diva_formats::bindings) -> FUN_1401db160 slots, read per button like FUN_1401dbd70;
//! docs/RE/keyconfig.md#mikupadconfig.

use diva_formats::bindings::{
    FUNCTION_NAMES, PAD_DEFAULT, PHYS, PHYS_NAMES, SLOT_GROUP, SLOTS, apply_pad_table,
    function_group,
};

/// MM+ PC input id of each physical input (XInput FUN_1402b22c0 / FUN_1402b4060; stick
/// directions: up = negative Y, allmmp.c FUN_14069fdf0's caller). Right stick down is
/// `RSTICK_DOWN` (DirectInput's 157 is the right stick's right, FUN_1402b3d70).
pub const PHYS_ID: [u16; PHYS] = [
    11, 12, 13, 14, 152, 155, 153, 154, 156, 159, 157, 158, 3, 4, 5, 6, 9, 10, 8, 7,
];
pub const RSTICK_DOWN: usize = 10;

/// Pad input ids 3..17 and 152..161 in the input object's down set (+0x30, 3 u64).
pub const PAD_IDS: [u64; 3] = {
    let mut m = [0u64; 3];
    let mut id = 3;
    while id <= 161 {
        if id <= 17 || id >= 152 {
            m[id / 64] |= 1 << (id % 64);
        }
        id += 1;
    }
    m
};

/// FUN_1401dbd70's slot lists per button b (0x140cce170 ..): 0 Circle, 1 Cross, 2 Triangle,
/// 3 Square, 4 / 6 slide L, 5 / 7 slide R.
pub const BUTTON_SLOTS: [&[u8]; 8] = [
    &[6, 7, 20, 21, 24, 25, 26, 27, 30, 31, 32, 33, 34, 35, 36, 37],
    &[4, 5, 18, 19, 22, 23, 26, 27, 28, 29, 32, 33, 34, 35, 36, 37],
    &[0, 1, 16, 17, 18, 19, 20, 21, 28, 29, 30, 31, 32, 33, 36, 37],
    &[2, 3, 16, 17, 22, 23, 24, 25, 28, 29, 30, 31, 34, 35, 36, 37],
    &[8, 9, 10, 11],
    &[12, 13, 14, 15],
    &[8, 9, 10, 11],
    &[12, 13, 14, 15],
];

pub fn button_mask(b: u32) -> u64 {
    BUTTON_SLOTS
        .get(b as usize)
        .map_or(0, |l| l.iter().fold(0, |m, &s| m | 1 << s))
}

/// Slot of each bound physical input; docs/RE/keyconfig.md#mikupadconfig.
pub fn assign_slots(pad: &[u8; PHYS]) -> [Option<u8>; PHYS] {
    let mut out = [None; PHYS];
    let mut used = [0usize; 17];
    for (p, &f) in pad.iter().enumerate() {
        let Some(g) = function_group(f) else { continue };
        let slots: Vec<u8> = (0..SLOTS as u8)
            .filter(|&s| SLOT_GROUP[s as usize] as usize == g)
            .collect();
        out[p] = Some(slots[used[g] % slots.len()]);
        used[g] += 1;
    }
    out
}

fn has(down: &[u64; 3], id: u16) -> bool {
    let id = id as usize;
    down[id / 64] >> (id % 64) & 1 != 0
}

/// Physical inputs held (bit per input) from the pad ids of the down set.
pub fn held_inputs(down: &[u64; 3], rstick_down: bool) -> u32 {
    let mut held = 0;
    for (p, &id) in PHYS_ID.iter().enumerate() {
        let on = if p == RSTICK_DOWN {
            rstick_down
        } else {
            has(down, id)
        };
        if on {
            held |= 1 << p;
        }
    }
    held
}

pub fn slots_held(slots: &[Option<u8>; PHYS], held: u32) -> u64 {
    (0..PHYS)
        .filter(|p| held >> p & 1 != 0)
        .filter_map(|p| slots[p])
        .fold(0, |m, s| m | 1 << s)
}

pub struct Settings {
    pub pad: [u8; PHYS],
    /// `log_input`: log each change of a button's pad slots (tests).
    pub log_input: bool,
    /// Rejected entries, as written.
    pub rejected: Vec<String>,
}

/// The mod's config.toml: `[pad]` as the port's `[bindings.pad]` (unset inputs keep the 1.0.6
/// defaults).
pub fn parse_config(text: &str) -> Result<Settings, String> {
    let table: toml::Table = text.parse().map_err(|e| format!("{e}"))?;
    let mut pad = PAD_DEFAULT;
    let mut rejected = Vec::new();
    match table.get("pad") {
        Some(toml::Value::Table(t)) => {
            for (k, v) in apply_pad_table(t, &mut pad) {
                rejected.push(format!("pad.{k} = {v}"));
            }
        }
        Some(v) => rejected.push(format!("pad = {v}")),
        None => {}
    }
    let log_input = table.get("log_input").and_then(toml::Value::as_bool) == Some(true);
    Ok(Settings {
        pad,
        log_input,
        rejected,
    })
}

/// One line per input for the log.
pub fn describe(pad: &[u8; PHYS]) -> String {
    PHYS_NAMES
        .iter()
        .zip(pad)
        .map(|(n, &f)| format!("{n}={}", FUNCTION_NAMES[f as usize]))
        .collect::<Vec<_>>()
        .join(" ")
}

#[cfg(test)]
mod tests {
    use super::*;
    use diva_formats::bindings::NONE;

    #[test]
    fn button_lists_follow_the_slot_groups() {
        // b -> note group (Circle, Cross, Triangle, Square) and the combos holding it.
        let note = [3usize, 2, 0, 1];
        for (b, &g) in note.iter().enumerate() {
            let bit = diva_formats::bindings::group_mask(g);
            for s in 0..SLOTS {
                let sg = SLOT_GROUP[s] as usize;
                let want = diva_formats::bindings::group_mask(sg) & bit != 0;
                assert_eq!(button_mask(b as u32) >> s & 1 != 0, want, "b {b} slot {s}");
            }
        }
        assert_eq!(button_mask(4), 0xf00);
        assert_eq!(button_mask(7), 0xf000);
        assert_eq!(button_mask(8), 0);
    }

    #[test]
    fn default_slots_are_distinct_per_group() {
        let slots = assign_slots(&PAD_DEFAULT);
        // L, ZL, left stick left, right stick left: the four slide L slots.
        assert_eq!(
            [slots[0], slots[2], slots[7], slots[11]],
            [8, 9, 10, 11].map(Some)
        );
        assert_eq!(
            [slots[1], slots[3], slots[5], slots[9]],
            [12, 13, 14, 15].map(Some)
        );
        // D-pad up then face up: Triangle 0 / 1.
        assert_eq!((slots[12], slots[18]), (Some(0), Some(1)));
        assert_eq!(slots[4], None);
        let mut all = PAD_DEFAULT;
        all[0] = 18;
        all[1] = 8;
        all[2] = 8;
        all[3] = 8;
        let s = assign_slots(&all);
        assert_eq!(
            (s[0], s[1], s[2], s[3]),
            (Some(36), Some(16), Some(17), Some(16))
        );
    }

    #[test]
    fn held_maps_through_the_buttons() {
        let mut pad = [NONE; PHYS];
        pad[17] = 3; // face down -> Circle
        pad[16] = 10; // face right -> Triangle + Circle
        let slots = assign_slots(&pad);
        let mut down = [0u64; 3];
        down[0] |= 1 << 10; // A (bottom)
        let held = held_inputs(&down, false);
        assert_eq!(held, 1 << 17);
        let m = slots_held(&slots, held);
        assert_eq!(m & button_mask(0), 1 << 6);
        assert_eq!(m & button_mask(2), 0);
        down[0] |= 1 << 9; // B (right)
        let m = slots_held(&slots, held_inputs(&down, false));
        assert_eq!(m & button_mask(2), 1 << 20);
        assert_eq!(m & button_mask(0), 1 << 6 | 1 << 20);
    }

    #[test]
    fn right_stick_down_ignores_id_157() {
        let mut down = [0u64; 3];
        down[2] |= 1 << (157 - 128);
        assert_eq!(held_inputs(&down, false), 0);
        assert_eq!(held_inputs(&down, true), 1 << RSTICK_DOWN);
        down[2] = 1 << (152 - 128);
        assert_eq!(held_inputs(&down, false), 1 << 4);
    }

    #[test]
    fn pad_ids_skip_the_keyboard() {
        assert_eq!(PAD_IDS[0], 0x3fff8);
        assert_eq!(PAD_IDS[1], 0);
        assert_eq!(PAD_IDS[2], 0x3ff << 24);
        for id in PHYS_ID {
            assert!(has(&PAD_IDS, id));
        }
    }

    #[test]
    fn config_parses() {
        let c = parse_config("log_input = true\n[pad]\nface_down = \"circle\"\nzz = \"cross\"\n")
            .unwrap();
        assert_eq!(c.pad[17], 3);
        assert_eq!(c.pad[16], PAD_DEFAULT[16]);
        assert_eq!(c.rejected.len(), 1);
        assert!(c.log_input);
        assert_eq!(parse_config("").unwrap().pad, PAD_DEFAULT);
        assert!(parse_config("[pad").is_err());
        let shipped = include_str!("../../../mods/MikuPadConfig/config.toml");
        let c = parse_config(shipped).unwrap();
        assert!(c.rejected.is_empty(), "{:?}", c.rejected);
        assert_eq!(c.pad, PAD_DEFAULT);
        assert!(!c.log_input);
    }
}
