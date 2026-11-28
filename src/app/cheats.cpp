// cheats.cpp - see cheats.h
#include "cheats.h"

// address -> 34010 bit address of the word that holds it
static u32 bitaddr(u32 a) { return a * 8; }

// infinite turbo: the turbo meter of player n is a word of the player data blocks (PxDATA +
// ply_turbo in the sources: P1DATA..P4DATA, 0x130 bits apart, i.e. 0x26 MAME-2003 byte
// addresses). Found with the source code's link maps (T.E. 4.0, SE 5.02, Maximum Hangtime 1.3)
// and by watching the meter in the emulator for the other revisions.
static void add_turbo(std::vector<cheat_def> &l, const char *game, const char *version, u32 p1, u8 full)
{
	static const char *ids[4] = { "turbo1", "turbo2", "turbo3", "turbo4" };
	static const char *es[4] = { "Turbo infinito J1", "Turbo infinito J2", "Turbo infinito J3", "Turbo infinito J4" };
	static const char *en[4] = { "Infinite turbo P1", "Infinite turbo P2", "Infinite turbo P3", "Infinite turbo P4" };
	for (int p = 0; p < 4; p++)
		l.push_back({ game, version, ids[p], es[p], en[p], "La barra de turbo de ese jugador (o de la CPU que lo lleve) no se gasta.",
		              "That player's turbo bar (or the CPU's, if it plays that position) never runs out.", cheat_kind::hold,
		              { { p1 + 0x26u * u32(p), full, 0 } } });
}

static const std::vector<cheat_def> &all_cheats()
{
	static const std::vector<cheat_def> list = [] {
		std::vector<cheat_def> l;
		add_turbo(l, "nbajam", "3.01", 0x21CA7A, 0x2F);
		add_turbo(l, "nbajamte", "4.0", 0x21CC6C, 0x2F);
		add_turbo(l, "nbajamse", "5.02", 0x21DC58, 0x2F);
		add_turbo(l, "nbahangt", "*", 0x226464, 0x33);     // L1.3 and L1.1
		add_turbo(l, "nbamht", "1.3", 0x226464, 0x33);
		add_turbo(l, "nbamht", "1.03", 0x226470, 0x33);
		return l;
	}();
	return list;
}

// no CMOS unlocks in this saga (the hidden players are entered with initials and a birthday)
static const std::vector<cheat_def> &cmos_cheats()
{
	static const std::vector<cheat_def> list;
	return list;
}

std::vector<const cheat_def *> cheats_for(const std::string &game, const std::string &version)
{
	std::vector<const cheat_def *> r;
	std::string v = version;
	for (auto *l : { &cmos_cheats(), &all_cheats() })
		for (auto &c : *l)
			if (game == c.game && (std::string(c.version) == "*" || v == c.version)) r.push_back(&c);
	return r;
}

void cheat_hold(arcade_machine &m, const cheat_def &c)
{
	for (auto &p : c.pokes) m.cheat_write(bitaddr(p.addr), p.on, 0x00ff);
}

void cheat_once(arcade_machine &m, const cheat_def &c)
{
	cheat_hold(m, c);
}

static int low_byte(arcade_machine &m, u32 a)
{
	u16 v = 0;
	return m.cheat_read(bitaddr(a), v) ? (v & 0xff) : -1;
}

bool cheat_cmos_get(arcade_machine &m, const cheat_def &c)
{
	for (auto &p : c.pokes)
		if (low_byte(m, p.addr) != p.on) return false;
	return true;
}

bool cheat_cmos_set(arcade_machine &m, const cheat_def &c, bool on)
{
	int delta = 0;
	for (auto &p : c.pokes)
	{
		int old = low_byte(m, p.addr);
		if (old < 0) return false;
		int nv = on ? p.on : p.off;
		delta += nv - old;
		m.cheat_write(bitaddr(p.addr), u16(nv), 0x00ff);
	}
	if (c.ck_hi)
	{
		// checksum = ~sum: it goes down by what the bytes went up
		int hi = low_byte(m, c.ck_hi), lo = low_byte(m, c.ck_lo);
		if (hi < 0 || lo < 0) return false;
		u16 ck = u16(((hi << 8) | lo) - delta);
		m.cheat_write(bitaddr(c.ck_hi), ck >> 8, 0x00ff);
		m.cheat_write(bitaddr(c.ck_lo), ck & 0xff, 0x00ff);
	}
	return true;
}
