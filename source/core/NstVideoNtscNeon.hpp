// Part of Nestopia. Distributed under GPL-2.0-or-later.
#ifndef NST_VIDEO_NTSC_NEON_H
#define NST_VIDEO_NTSC_NEON_H

#include <arm_neon.h>
#include "../nes_ntsc/nes_ntsc.h"

namespace Nes
{
	namespace Core
	{
		namespace Video
		{
			// Each of three input pixels contributes to 14 outputs, starting
			// at offsets 0, 2 and 4 in a group of seven. Split at group
			// boundaries so each kernel is read once per input pixel.
			struct NtscNeon
			{
				struct Kernel
				{
					uint32x4_t a,b,c,d;
				};

				struct Color
				{
					Kernel k[3];
				};

				Color colors[nes_ntsc_burst_count][nes_ntsc_palette_size];

				void Init(const nes_ntsc_t& lut)
				{
					for (unsigned p=0; p < nes_ntsc_burst_count; ++p)
					{
						for (unsigned i=0; i < nes_ntsc_palette_size; ++i)
						{
							// Only the low 32 bits of each unsigned sum can
							// affect NES_NTSC_CLAMP_ and the 24-bit RGB output.
							uint32_t v[42];
							for (unsigned j=0; j < 42; ++j)
								v[j] = uint32_t(lut.table[i][p*nes_ntsc_burst_size+j]);

							Kernel* const k = colors[p][i].k;
							// b and d use only three lanes. The last lane
							// is padding and is never written to the output.
							k[0].a = vld1q_u32(v);
							k[0].b = vld1q_u32(v+4);
							k[0].c = vld1q_u32(v+7);
							k[0].d = vld1q_u32(v+11);

							k[1].a = vcombine_u32(vld1_u32(v+14),vld1_u32(v+26));
							k[1].b = vld1q_u32(v+16);
							k[1].c = vld1q_u32(v+19);
							k[1].d = vld1q_u32(v+23);

							k[2].a = vld1q_u32(v+38);
							k[2].b = vld1q_u32(v+28);
							k[2].c = vld1q_u32(v+31);
							k[2].d = vld1q_u32(v+35);
						}
					}
				}

				static inline uint32x4_t Rgb(uint32x4_t raw)
				{
					const uint32x4_t sub = vshrq_n_u32(raw,9) & vdupq_n_u32(nes_ntsc_clamp_mask);
					const uint32x4_t clamp = vdupq_n_u32(nes_ntsc_clamp_add) - sub;
					raw = (raw | clamp) & (clamp - sub);
					return (vshrq_n_u32(raw,5) & vdupq_n_u32(0xFF0000)) |
					       (vshrq_n_u32(raw,3) & vdupq_n_u32(0x00FF00)) |
					       (vshrq_n_u32(raw,1) & vdupq_n_u32(0x0000FF));
				}

				struct Row
				{
					uint32x4_t lo,hi,prev1,late1,late2;

					inline void Advance(const Kernel& x,const Kernel& y,const Kernel& z)
					{
						lo = (x.c + y.c) + (z.c + late2);
						hi = x.d + y.d + z.d;
						late1 = prev1;
						prev1 = y.a;
						late2 = z.a;
					}

					inline void Emit(const Kernel& x,const Kernel& y,const Kernel& z,uint32_t* dst)
					{
						// y.a holds two taps for this group and two for
						// the group after next. z starts at output four.
						const uint32x4_t first = Rgb(lo + x.a + vextq_u32(late1,y.a,2));
						const uint32x4_t last = Rgb((hi + x.b) + (y.b + z.b));
						Advance(x,y,z);
						vst1q_u32(dst,first);
						vst1_u32(dst+4,vget_low_u32(last));
						vst1q_lane_u32(dst+6,last,2);
					}
				};

				// As in NES_NTSC_BEGIN_ROW, one initial pixel, then
				// groups of three input pixels and a final background group.
				inline void BlitRow(const uint16_t* src,uint32_t* dst,unsigned groups,unsigned phase,unsigned bg) const
				{
					const Color* const table = colors[phase];
					const Kernel* const pad = table[bg].k;
					Row row;
					row.prev1 = pad[1].a;
					row.late2 = pad[2].a;
					row.Advance(pad[0],pad[1],table[*src++].k[2]);
					for (; groups; --groups, src+=3, dst+=7)
						row.Emit(table[src[0]].k[0],table[src[1]].k[1],table[src[2]].k[2],dst);
					row.Emit(pad[0],pad[1],pad[2],dst);
				}
			};
		}
	}
}

#endif
