#pragma once
#include <vector>
#include "Params.h"
struct FactoryPreset { const char* group; const char* name; std::vector<std::pair<P::Id, float>> v; };
inline const std::vector<FactoryPreset>& factoryPresets()
{
    using namespace P;
    static const std::vector<FactoryPreset> list {
        { "Départ", "Page blanche", {} },
        { "Départ", "Voix propre", { {lvl,85},{bal,75},{amb,14},{hpf,85},{mud,-1.1f},{pres,0.9f},{air,1.1f},{dees,40},{comp,38},{drive,8},{rev,16},{rev_typ,0},{rev_dec,1.2f} } },
        { "Départ", "Voix douce", { {lvl,85},{bal,75},{amb,18},{hpf,75},{body,1},{mud,-0.8f},{air,1.6f},{dees,48},{comp,30},{drive,6},{rev,20},{rev_typ,0},{rev_dec,1.6f},{rev_pre,30} } },
        { "Rap", "Couplet frontal", { {lvl,85},{bal,75},{amb,16},{hpf,95},{body,1.5f},{mud,-1.6f},{pres,1.4f},{air,0.9f},{dees,48},{comp,58},{comp_sty,1},{drive,22},{tone,18},{rev,13},{rev_typ,1},{rev_dec,0.5f} } },
        { "Rap", "Drill sombre", { {lvl,85},{bal,75},{amb,16},{hpf,90},{body,2.5f},{mud,-1.4f},{pres,0.9f},{air,-0.5f},{dees,45},{comp,64},{comp_sty,2},{drive,34},{rev,20},{rev_typ,3},{rev_dec,2.2f},{rev_duck,60},{dly,18},{dly_div,4},{dly_lofi,1} } },
        { "Rap", "Boom bap", { {lvl,85},{bal,75},{amb,16},{hpf,110},{body,2},{mud,-0.9f},{pres,1.1f},{dees,35},{comp,55},{comp_sty,1},{drive,42},{rev,12},{rev_typ,1},{rev_dec,0.7f},{dly,14},{dly_div,7},{dly_lofi,1} } },
        { "Rap", "Ad-libs larges", { {lvl,85},{bal,75},{amb,16},{hpf,180},{mud,-1.8f},{pres,1.4f},{air,1.8f},{dees,50},{comp,62},{tone,30},{dbl,70},{rev,34},{rev_dec,1.8f},{dly,30},{dly_pp,1},{dly_div,4},{phn_on,1},{phn,35} } },
        { "Rap", "Trap agressive", { {lvl,85},{bal,75},{amb,14},{hpf,105},{body,1},{mud,-1.8f},{pres,2.2f},{air,1.4f},{dees,55},{comp,74},{comp_sty,2},{drive,38},{tone,26},{rev,14},{rev_typ,0},{rev_dec,1.0f},{dly,16},{dly_div,4},{dly_pp,1} } },
        { "Rap", "Freestyle radio", { {lvl,85},{bal,75},{amb,10},{hpf,110},{body,1.2f},{mud,-1.5f},{pres,1.8f},{air,0.6f},{dees,48},{comp,72},{comp_sty,1},{drive,28},{tone,12},{rev,6},{rev_typ,1},{rev_dec,0.4f} } },
        { "Rap", "Rage", { {lvl,85},{bal,75},{amb,18},{tune_on,1},{tune_spd,4},{hpf,120},{mud,-1.6f},{pres,2.0f},{air,1.8f},{dees,58},{comp,76},{comp_sty,2},{drive,48},{tone,34},{dst_on,1},{dst,14},{rev,24},{rev_typ,3},{rev_dec,2.0f},{rev_duck,60},{dly,22},{dly_div,4},{dly_pp,1} } },
        { "Mélodique", "Trap mélodique", { {lvl,85},{bal,75},{amb,20},{tune_on,1},{tune_spd,8},{hpf,100},{mud,-1.4f},{pres,1.1f},{air,1.8f},{dees,52},{comp,58},{tone,28},{drive,12},{dbl,24},{rev,30},{rev_dec,2.4f},{rev_duck,45},{dly,24},{dly_div,4},{dly_pp,1} } },
        { "Mélodique", "Robot assumé", { {lvl,85},{bal,75},{amb,20},{tune_on,1},{tune_spd,0},{hpf,110},{mud,-1.4f},{pres,1.4f},{air,2.0f},{dees,55},{comp,66},{tone,35},{chorus,18},{rev,28},{rev_dec,2},{dly,22},{dly_div,6} } },
        { "Mélodique", "Justesse invisible", { {lvl,85},{bal,75},{amb,20},{tune_on,1},{tune_spd,70},{tune_amt,75},{hpf,80},{mud,-0.9f},{pres,0.7f},{air,1.4f},{dees,40},{comp,42},{rev,22},{rev_dec,1.8f} } },
        { "Mélodique", "Nuage", { {lvl,85},{bal,75},{amb,20},{tune_on,1},{tune_spd,15},{hpf,120},{mud,-1.4f},{air,2.2f},{dees,58},{comp,55},{tone,25},{chorus,30},{dbl,45},{rev,48},{rev_typ,3},{rev_dec,4.5f},{rev_duck,55},{dly,30},{dly_pp,1},{dly_div,6} } },
        { "Mélodique", "Mélo drill", { {lvl,85},{bal,75},{amb,18},{tune_on,1},{tune_spd,10},{hpf,105},{body,1},{mud,-1.5f},{pres,1.2f},{air,1.2f},{dees,52},{comp,62},{comp_sty,1},{drive,20},{tone,22},{dbl,20},{rev,26},{rev_typ,3},{rev_dec,2.4f},{rev_duck,58},{dly,22},{dly_div,6},{dly_lofi,1} } },
        { "Mélodique", "Afro soleil", { {lvl,85},{bal,75},{amb,20},{tune_on,1},{tune_spd,18},{hpf,95},{body,0.8f},{mud,-1.3f},{pres,1.3f},{air,2.0f},{dees,52},{comp,54},{tone,26},{drive,12},{dbl,34},{rev,28},{rev_typ,0},{rev_dec,1.6f},{rev_pre,25},{dly,24},{dly_div,6},{dly_pp,1},{dly_fb,34} } },
        { "Mélodique", "Hyperpop", { {lvl,85},{bal,75},{amb,14},{tune_on,1},{tune_spd,0},{hpf,140},{mud,-1.8f},{pres,2.0f},{air,2.6f},{dees,62},{comp,78},{comp_sty,2},{drive,30},{tone,48},{chorus,24},{dbl,50},{rev,24},{rev_dec,1.2f},{dly,18},{dly_div,1},{dly_pp,1} } },
        { "Chant", "Pop brillante", { {lvl,85},{bal,75},{amb,22},{hpf,95},{mud,-1.4f},{pres,1.1f},{air,2.2f},{dees,55},{comp,52},{tone,32},{dbl,18},{rev,26},{rev_dec,1.7f},{rev_pre,35},{dly,16},{dly_div,4} } },
        { "Chant", "Ballade intime", { {lvl,85},{bal,75},{amb,22},{hpf,70},{body,1.5f},{mud,-0.7f},{air,1.6f},{dees,40},{comp,44},{drive,10},{rev,32},{rev_typ,2},{rev_dec,2.8f},{rev_pre,45},{rev_duck,25} } },
        { "Chant", "RnB soyeux", { {lvl,85},{bal,75},{amb,22},{hpf,80},{body,1},{mud,-1.1f},{pres,0.5f},{air,2.0f},{dees,50},{comp,50},{drive,14},{tone,18},{dbl,28},{rev,30},{rev_dec,2.1f},{rev_pre,30},{dly,20},{dly_div,6},{dly_pp,1} } },
        { "Chant", "Rock poussé", { {lvl,85},{bal,75},{amb,22},{hpf,110},{body,1},{mud,-1.4f},{pres,1.8f},{air,0.9f},{dees,40},{comp,70},{comp_sty,2},{drive,55},{rev,20},{rev_typ,1},{rev_dec,0.9f},{dly,12},{dly_sync,0},{dly_ms,110},{dly_fb,10} } },
        { "Chant", "Variété française", { {lvl,85},{bal,75},{amb,20},{hpf,85},{body,1},{mud,-1.0f},{pres,1.3f},{air,1.6f},{dees,46},{comp,50},{drive,12},{tone,14},{rev,28},{rev_typ,0},{rev_dec,2.0f},{rev_pre,40},{dly,12},{dly_div,7} } },
        { "Chant", "Murmure", { {lvl,85},{bal,75},{amb,12},{hpf,70},{body,2},{mud,-0.8f},{air,2.4f},{dees,64},{comp,64},{drive,8},{tone,16},{dbl,22},{rev,20},{rev_typ,1},{rev_dec,1.0f} } },
        { "Chant", "Chœurs en fond", { {lvl,85},{bal,50},{amb,22},{hpf,200},{body,-2},{mud,-1.8f},{pres,-0.9f},{air,1.4f},{dees,65},{comp,65},{chorus,35},{dbl,85},{rev,45},{rev_typ,2},{rev_dec,3},{rev_duck,0} } },
        { "Harmonies", "Refrain à la tierce", { {lvl,85},{bal,75},{amb,22},{harm_on,1},{harm_typ,0},{harm,48},{harm_wid,85},{hpf,95},{mud,-1.4f},{pres,1.0f},{air,1.9f},{dees,54},{comp,55},{tone,22},{rev,28},{rev_dec,1.9f},{rev_pre,30},{dly,14},{dly_div,6},{dly_pp,1} } },
        { "Harmonies", "Gospel", { {lvl,85},{bal,75},{amb,26},{harm_on,1},{harm_typ,4},{harm,62},{harm_wid,100},{hpf,90},{body,1},{mud,-1.4f},{air,1.6f},{dees,52},{comp,56},{drive,14},{rev,38},{rev_typ,2},{rev_dec,2.6f},{rev_pre,35},{rev_duck,20} } },
        { "Harmonies", "Trap en tierces", { {lvl,85},{bal,75},{amb,18},{tune_on,1},{tune_spd,6},{harm_on,1},{harm_typ,2},{harm,46},{harm_wid,90},{hpf,105},{mud,-1.5f},{pres,1.2f},{air,1.8f},{dees,55},{comp,60},{tone,28},{drive,14},{rev,28},{rev_dec,2.2f},{rev_duck,48},{dly,22},{dly_div,4},{dly_pp,1} } },
        { "Harmonies", "Octave fantôme", { {lvl,85},{bal,75},{amb,18},{harm_on,1},{harm_typ,5},{harm,40},{harm_wid,70},{hpf,80},{body,1.5f},{mud,-1.2f},{air,1.4f},{dees,52},{comp,60},{drive,20},{rev,32},{rev_typ,3},{rev_dec,3.0f},{rev_duck,50} } },
        { "Harmonies", "Quinte épique", { {lvl,85},{bal,75},{amb,24},{harm_on,1},{harm_typ,3},{harm,50},{harm_wid,100},{hpf,100},{mud,-1.4f},{pres,1.2f},{air,1.6f},{dees,50},{comp,62},{drive,18},{rev,46},{rev_typ,2},{rev_dec,4.0f},{rev_duck,35} } },
        { "Parole", "Podcast", { {lvl,85},{bal,75},{gate_on,1},{gate_thr,-52},{hpf,75},{body,2},{mud,-1.1f},{pres,0.9f},{air,0.7f},{dees,45},{comp,56},{drive,6} } },
        { "Parole", "Voix off cinéma", { {lvl,85},{bal,75},{hpf,55},{body,4},{mud,-0.9f},{pres,1.1f},{air,0.9f},{dees,40},{comp,60},{drive,16},{rev,8},{rev_typ,1},{rev_dec,0.5f} } },
        { "Parole", "Livestream", { {lvl,85},{bal,75},{gate_on,1},{gate_thr,-48},{hpf,100},{mud,-1.4f},{pres,1.4f},{air,0.9f},{dees,50},{comp,68},{comp_sty,1} } },
        { "Parole", "Slam", { {lvl,85},{bal,75},{amb,14},{hpf,75},{body,2},{mud,-1.2f},{pres,1.1f},{air,0.9f},{dees,44},{comp,54},{comp_sty,1},{drive,18},{rev,16},{rev_typ,1},{rev_dec,0.8f} } },
        { "Effets", "Appel manqué", { {lvl,80},{phn_on,1},{phn,100},{comp,60},{comp_sty,2},{dst_on,1},{dst,22},{rev,10},{rev_typ,1},{rev_dec,0.4f} } },
        { "Effets", "Cassette fondue", { {lvl,80},{lof_on,1},{lof,62},{flt_on,1},{flt,-32},{comp,50},{drive,38},{chorus,28},{rev,24},{dly,22},{dly_lofi,1} } },
        { "Effets", "Mégaphone", { {lvl,80},{phn_on,1},{phn,80},{dst_on,1},{dst,68},{comp,60},{dly,14},{dly_sync,0},{dly_ms,95},{dly_fb,20} } },
        { "Effets", "Orbite", { {lvl,80},{pan_on,1},{pan,75},{flg_on,1},{flg,45},{hpf,130},{air,3},{dees,50},{comp,52},{rev,44},{rev_typ,3},{rev_dec,5},{dly,34},{dly_pp,1},{dly_div,6},{dly_fb,52} } },
        { "Effets", "Sous l'eau", { {lvl,80},{flt_on,1},{flt,-66},{chorus,55},{flg_on,1},{flg,30},{comp,55},{rev,50},{rev_typ,3},{rev_dec,4} } },
        { "Effets", "Talkie-walkie", { {lvl,80},{phn_on,1},{phn,100},{dst_on,1},{dst,45},{lof_on,1},{lof,30},{comp,70},{comp_sty,2} } },
        { "Effets", "Voix de démon", { {lvl,80},{harm_on,1},{harm_typ,5},{harm,85},{harm_wid,40},{hpf,60},{body,3},{comp,66},{comp_sty,2},{dst_on,1},{dst,24},{drive,40},{rev,34},{rev_typ,3},{rev_dec,3.5f} } },
    };
    return list;
}
// Réglages liés au micro et au morceau : un preset ne les touche jamais
inline bool keptByPresets (P::Id i) { return i == P::in || i == P::out || i == P::lim_on || i == P::tune_key || i == P::tune_scl || i == P::live || i == P::match; }
