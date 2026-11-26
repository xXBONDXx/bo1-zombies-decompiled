// PACK-A-BOX MOD - not part of the original game. With +set fs_mods "... packabox" (mods/_stack/maps/_modstack.gsc);
// its mod.cfg requires mods/wonderweapons.

register()
{
	maps\_modstack::add( "_zombiemode_ffotd::main_start", maps\packabox\_packabox::main_start );
	maps\_modstack::add( "_zombiemode_ffotd::main_end", maps\packabox\_packabox::main_end );
}
