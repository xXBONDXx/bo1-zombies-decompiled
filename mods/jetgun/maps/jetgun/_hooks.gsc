// JET GUN MOD - not part of the original game. With +set fs_mods "... jetgun" (mods/_stack/maps/_modstack.gsc).

register()
{
	maps\_modstack::add( "_zombiemode_ffotd::main_start", maps\jetgun\_jetgun::main_start );
	maps\_modstack::add( "_zombiemode_ffotd::main_end", maps\jetgun\_jetgun::main_end );
}
