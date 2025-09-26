#ifndef __TWOLAME_H__
#define __TWOLAME_H__

/** MPEG modes */
typedef enum {
	TWOLAME_AUTO_MODE = -1, /**< Choose Mode Automatically */
	TWOLAME_STEREO = 0,		/**< Stereo */
	TWOLAME_JOINT_STEREO,	/**< Joint Stereo */
	TWOLAME_DUAL_CHANNEL,	/**< Dual Channel */
	TWOLAME_MONO,			/**< Mono */
	TWOLAME_NOT_SET
} TWOLAME_MPEG_mode;

/** MPEG Version.
 *
 *	MPEG2 is for Lower Sampling Frequencies - LSF < 32000.
 */
typedef enum {
	TWOLAME_MPEG2 = 0,	/**< MPEG-2	 - for sample rates less than 32k */
	TWOLAME_MPEG1		/**< MPEG-1 */
} TWOLAME_MPEG_version;

/** Opaque structure for the twolame encoder options. */
struct twolame_options_struct;

/** Opaque data type for the twolame encoder options. */
typedef struct twolame_options_struct twolame_options;

#endif /* _TWOLAME_H_ */
