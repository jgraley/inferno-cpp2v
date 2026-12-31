#ifndef VN_COMMANDS_HPP
#define VN_COMMANDS_HPP

#include "helpers/transformation.hpp"
#include "uniquify_identifiers.hpp"
#include "helpers/simple_compare.hpp"
#include "tree/misc.hpp"
#include "indenter.hpp"
#include "vn/vn_step.hpp"
#include "vn_types.hpp"

#include <any> // to dep-break the generated headers

// Dep-break AvailableNodeData because node_names.hpp will be big
class AvailableNodeData;

namespace VN 
{
class VNLangActions;
class VNStep;
class VNLangRecogniser;
struct ScriptKit
{
	class VNScript *vn_script;
	vector< shared_ptr<VN::VNStep> > *step_sequence;
	string script_filepath;
};


class Command : public Traceable,
                public enable_shared_from_this<Command>
{
public:	
	typedef std::list<shared_ptr<Command>> List; 
	Command( any loc_ );
    ~Command();

	// Called first, anywhere. Can add to the list if desired, or do things with the vn or recogniser.
	virtual void OnParseImmediate( list<shared_ptr<VN::Command>> &commands, VNLangActions *vn, VNLangRecogniser *recogniser );

	// Called on a sequence of commands when EMBED (⇒) is specified. Try to determine the "through"s
	virtual TreePtr<Node> OnParseEmbedded( TreePtr<Node> node, VNLangActions *vn ); // return NULL if cannot decay 
	
	// Called on a sequence of commands after the parse - only top level is returned by the parser
	virtual void Execute( const ScriptKit &kit ) const;

protected:
	const any loc;
};


class DesignationCommand : public Command
{
public:	
	DesignationCommand( shared_ptr<Gnomon> gnomon_, any loc_ );
	void OnParseImmediate( list<shared_ptr<VN::Command>> &commands, VNLangActions *vn, VNLangRecogniser *recogniser ) override;
	string GetTrace() const final;
	
private:
	shared_ptr<Gnomon> gnomon;
};


class EngineCommand : public Command
{
public:	
	EngineCommand( TreePtr<Node> pattern_, any loc );
	TreePtr<Node> OnParseEmbedded( TreePtr<Node> node, VNLangActions *vn ) final; 
	void Execute( const ScriptKit &kit ) const final;
	
	TreePtr<Node> GetPattern() const;
	
	string GetTrace() const final;
	
private:
	const TreePtr<Node> stem;
};


class DesignationUsage : public Command
{
public:	
	DesignationUsage( wstring name_, any loc );
	TreePtr<Node> OnParseEmbedded( TreePtr<Node> node, VNLangActions *vn ) final; 
		
	string GetTrace() const final;
	
private:
	const wstring name;
};


class PatternCommand : public Command
{
public:	
	PatternCommand( TreePtr<Node> pattern_, any loc );
	TreePtr<Node> OnParseEmbedded( TreePtr<Node> node, VNLangActions *vn ) final; 
		
	string GetTrace() const final;
	
private:
	const TreePtr<Node> pattern;
};

	
class AttributeCommand : public Command
{
public:	
	AttributeCommand( any loc );
	TreePtr<Node> OnParseEmbedded( TreePtr<Node> node, VNLangActions *vn ) final; 
	void Execute( const ScriptKit &kit ) const final;

	string GetTrace() const final;	
};
	
};

#endif
