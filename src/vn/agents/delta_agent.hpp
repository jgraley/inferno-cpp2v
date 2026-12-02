#ifndef DELTA_COMPARE_OP_AGENT_HPP
#define DELTA_COMPARE_OP_AGENT_HPP

#include "common/common.hpp"
#include "autolocating_agent.hpp"
#include "../scr_engine.hpp" 

namespace VN
{ 

/// Agent that is used in a combined search/replace path to seperate search 
/// and replace sub-patterns. During search, the `through` pointer will be 
/// followed and the sub-pattern found there must match. During replace, the 
/// sub-pattern under `overlay` is used to reconstruct the output tree.
/// If the replace pattern under `overlay` contains wildcards, these will 
/// be overlayed over the pattern under `through`, to the extent that this
/// is unambiguous and the structures of the two subtrees match.
class DeltaAgent : public virtual AutolocatingAgent,
                   public StartsOverlay
{  
public:
    SPECIAL_NODE_FUNCTIONS
    shared_ptr<const Node> GetPatternPtr() const
    {
        return shared_from_this();
    }
    
    virtual shared_ptr<PatternQuery> GetPatternQuery() const;                
    virtual list<PatternLink> GetVisibleChildren( Path v ) const;

    ReplacePatchPtr GenReplaceLayoutImpl( const ReplaceKit &kit, 
                                          PatternLink me_plink, 
                                          XLink key_xlink,
                                          const SCREngine *acting_engine ) final;

    virtual void StartPlanOverlay(SCREngine *acting_engine);
    
    NodeBlock GetGraphBlockInfo() const final;
    TreePtr<Node> through;
    TreePtr<Node> overlay;
    const TreePtrInterface *GetThrough() const 
    {
        return &through;
    }
    const TreePtrInterface *GetOverlay() const 
    {
        return &overlay;
    }
    string GetDesignationNameHint() const final
    {
		return "delta";  // Stop looking at children here, to keep length of string sane
	}   
	
private:
	Syntax::Production GetAgentProduction( const VN::RendererInterface *renderer, Syntax::Policy policy ) const final;
	string GetAgentRender( VN::RendererInterface *renderer, Syntax::Production surround_prod, Syntax::Policy policy ) const final;  
};

};

#endif
