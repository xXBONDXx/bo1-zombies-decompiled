// WALL WEAPONS MOD - not part of the original game. With +set fs_mods "... wallguns" (mods/_stack/maps/_modstack.gsc).

register()
{
	maps\_modstack::add( "_zombiemode_ffotd::main_start", maps\wallguns\_wallguns::main_start );
	maps\_modstack::add( "_zombiemode_ffotd::main_end", maps\wallguns\_wallguns::main_end );
}
