// MULTIPLIER MOD - not part of the original game. With +set fs_mods "... multiplier" (mods/_stack/maps/_modstack.gsc).
// Every map: the shared hooks at the start and the end of maps\_zombiemode::main().

register()
{
	maps\_modstack::add( "_zombiemode_ffotd::main_start", maps\multiplier\_multiplier::main_start );
	maps\_modstack::add( "_zombiemode_ffotd::main_end", maps\multiplier\_multiplier::main_end );
}
