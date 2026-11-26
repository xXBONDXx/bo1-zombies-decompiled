// MORE WEAPONS MOD - not part of the original game. With +set fs_mods "... moreweapons" (mods/_stack/maps/_modstack.gsc).

register()
{
	maps\_modstack::add( "_zombiemode_ffotd::main_start", maps\moreweapons\_moreweapons::main_start );
	maps\_modstack::add( "_zombiemode_ffotd::main_end", maps\_modweapons::fix_wall_hints );
}
